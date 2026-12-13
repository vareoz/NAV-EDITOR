const daemonEntry = process.argv.splice(2, 1)[0];
process.env.CAPCUT_BROWSER_BACKGROUND ??= "1";
const childProcess = require("node:child_process");
const spawn = childProcess.spawn;
let windowHost;
if (process.platform === "win32") {
  childProcess.spawn = function(command, args, options) {
    const browser = Array.isArray(args) && args.includes("--remote-debugging-pipe")
      && Array.isArray(options?.stdio) && options.stdio.length === 5
      && options.stdio[3] === "pipe" && options.stdio[4] === "pipe";
    const staged = browser && windowHost && !args.some(arg => arg.startsWith("--headless"));
    if (staged) args = require("./browserWindowPlacement.cjs").startupArguments(args, windowHost.placement);
    const child = spawn.call(this, command, args, options);
    if (browser) {
      // Bun 接管 Windows 管道后可能错误保留 connecting，阻塞 CDP 写入或退出时的 EOF。
      // 原生辅助进程存活时不能依赖 event loop 自然退出掩盖未完成的关闭。
      if (process.versions.bun && child.pid) for (const pipe of child.stdio || []) {
        if (pipe?.connecting && pipe.pending && (pipe.writable || pipe.readable) && !pipe.destroyed) pipe.connecting = false;
      }
      if (child.pid && staged) {
        globalThis.__capcutBrowserWindowReady = windowHost.register(child.pid);
        globalThis.__capcutBrowserWindowReady.catch(() => {});
        globalThis.__capcutBrowserWindowCreated = () => windowHost.created(child.pid);
      } else {
        delete globalThis.__capcutBrowserWindowReady;
        delete globalThis.__capcutBrowserWindowCreated;
      }
    }
    return child;
  };
}
let stopping = false;
const stop = () => {
  if (stopping) return;
  stopping = true;
  // The pinned daemon's watchdog closes browsers even while launch is pending.
  process.emit("SIGTERM");
};
process.on("message", async (message) => {
  if (message?.type === "stop") stop();
  if (message?.type === "browser-window-mode" && ["automatic", "paused"].includes(message.mode)) {
    let error;
    try { await windowHost?.mode(message.mode); } catch { error = "window_controller_unavailable"; }
    if (process.connected) process.send({ type: "browser-window-ack", id: message.id, error }, () => {});
  }
});
process.once("disconnect", stop);
process.once("exit", () => windowHost?.close());
(async () => {
  if (process.platform === "win32" && process.env.CAPCUT_BROWSER_BACKGROUND === "1") {
    windowHost = await require("./browserWindowHost.cjs").startBrowserWindowHost(spawn, { onFailure: stop });
  }
  if (stopping) { windowHost?.close(); process.exit(0); }
  require(daemonEntry);
})().catch(() => {
  console.error("[capcut-browser][window] window_controller_start_failed");
  windowHost?.close();
  process.exit(1);
});
