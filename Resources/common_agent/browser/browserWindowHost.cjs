const { join, isAbsolute } = require("node:path");

exports.startBrowserWindowHost = async function(spawn, { onFailure = () => {} } = {}) {
  const executable = process.versions.bun ? process.execPath : process.env.CAPCUT_BROWSER_WINDOW_BUN;
  const report = event => {
    console.error("[capcut-browser][window]", JSON.stringify(event));
    if (process.connected) process.send({ type: "browser-window-state", ...event }, () => {});
  };
  if (!executable || !isAbsolute(executable)) {
    report({ mode: "unavailable", code: "window_bun_unavailable" });
    return;
  }
  const child = spawn(executable, [join(__dirname, "browserWindowController.mjs")], {
    windowsHide: true, shell: false, stdio: ["ignore", "ignore", "pipe", "ipc"], serialization: "json",
  });
  let sequence = 0;
  let stopped = false;
  let failed = false;
  const pending = new Map();
  const fail = () => {
    for (const { reject, timer } of pending.values()) { clearTimeout(timer); reject(new Error("window_controller_exited")); }
    pending.clear();
    if (!stopped && !failed) {
      failed = true;
      report({ mode: "manual", code: "window_controller_exited" });
      onFailure();
    }
  };
  child.on("error", fail);
  child.on("exit", fail);
  child.stderr.on("data", () => {});
  child.on("message", message => {
    if (message?.type === "ack") {
      const request = pending.get(message.id);
      if (!request) return;
      pending.delete(message.id);
      clearTimeout(request.timer);
      if (message.error) request.reject(new Error(message.error)); else request.resolve(message.result);
    } else if (message?.type === "mode") report({ mode: message.mode });
    else if (message?.type === "warning") report({ code: message.code });
    else if (message?.type === "fatal") { report({ code: message.code }); fail(); }
  });
  const request = message => new Promise((resolve, reject) => {
    if (stopped || failed || !child.connected) { reject(new Error("window_controller_exited")); return; }
    const id = ++sequence;
    const timer = setTimeout(() => { pending.delete(id); reject(new Error("window_controller_timeout")); }, 5000);
    pending.set(id, { resolve, reject, timer });
    child.send({ ...message, id }, error => {
      if (!error || !pending.has(id)) return;
      pending.delete(id); clearTimeout(timer); reject(new Error("window_controller_exited"));
    });
  });
  const close = () => {
    stopped = true;
    fail();
    if (child.connected) child.disconnect();
  };
  try {
    const anchorPid = Number(process.env.CAPCUT_BROWSER_ANCHOR_PID) || undefined;
    const placement = await request({ type: "init", anchorPid });
    if (!placement || ![placement.x, placement.y, placement.width, placement.height].every(Number.isInteger)) {
      throw new Error("window_placement_unavailable");
    }
    report({ mode: "automatic", policy: "win32-offscreen-v2" });
    return { placement, register: pid => request({ type: "register", pid }),
      created: pid => request({ type: "created", pid }), mode: mode => request({ type: "mode", mode }), close };
  } catch (error) {
    close();
    if (error.message === "window_anchor_unavailable") {
      report({ mode: "unavailable", code: error.message });
      return;
    }
    throw error;
  }
};
