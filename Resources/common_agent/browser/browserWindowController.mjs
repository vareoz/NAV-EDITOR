import { dlopen, JSCallback, ptr, toArrayBuffer } from "bun:ffi";
import { join, basename } from "node:path";
import { BrowserWindowPolicy } from "./browserWindowPolicy.cjs";
import { startupPosition, restorePlacement, intersects } from "./browserWindowPlacement.cjs";

// 独立进程泵送 Win32 事件；仅处理持有进程句柄的受管浏览器，不记录键盘内容。
export function createBrowserWindowController({ ownerPid, anchorPid, emit }) {
  if (process.platform !== "win32" || process.arch !== "x64") throw new Error("window_platform_unsupported");
  const system = join(process.env.SystemRoot || "C:\\Windows", "System32");
  const kernel = dlopen(join(system, "kernel32.dll"), {
    OpenProcess: { args: ["u32", "i32", "u32"], returns: "ptr" },
    CloseHandle: { args: ["ptr"], returns: "i32" },
    WaitForSingleObject: { args: ["ptr", "u32"], returns: "u32" },
    QueryFullProcessImageNameW: { args: ["ptr", "u32", "ptr", "ptr"], returns: "i32" },
    CreateToolhelp32Snapshot: { args: ["u32", "u32"], returns: "ptr" },
    Process32FirstW: { args: ["ptr", "ptr"], returns: "i32" },
    Process32NextW: { args: ["ptr", "ptr"], returns: "i32" },
    GetModuleHandleW: { args: ["ptr"], returns: "ptr" },
  });
  const user = dlopen(join(system, "user32.dll"), {
    GetForegroundWindow: { args: [], returns: "ptr" },
    GetWindowThreadProcessId: { args: ["ptr", "ptr"], returns: "u32" },
    GetWindow: { args: ["ptr", "u32"], returns: "ptr" },
    GetTopWindow: { args: ["ptr"], returns: "ptr" },
    GetAncestor: { args: ["ptr", "u32"], returns: "ptr" },
    GetClassNameW: { args: ["ptr", "ptr", "i32"], returns: "i32" },
    WindowFromPoint: { args: ["i64"], returns: "ptr" },
    IsWindow: { args: ["ptr"], returns: "i32" },
    IsWindowVisible: { args: ["ptr"], returns: "i32" },
    IsIconic: { args: ["ptr"], returns: "i32" },
    ShowWindowAsync: { args: ["ptr", "i32"], returns: "i32" },
    GetWindowRect: { args: ["ptr", "ptr"], returns: "i32" },
    GetWindowPlacement: { args: ["ptr", "ptr"], returns: "i32" },
    SetWindowPlacement: { args: ["ptr", "ptr"], returns: "i32" },
    EnumDisplayMonitors: { args: ["ptr", "ptr", "ptr", "i64"], returns: "i32" },
    GetMonitorInfoW: { args: ["ptr", "ptr"], returns: "i32" },
    MonitorFromWindow: { args: ["ptr", "u32"], returns: "ptr" },
    GetDpiForWindow: { args: ["ptr"], returns: "u32" },
    SetThreadDpiAwarenessContext: { args: ["i64"], returns: "i64" },
    SetWindowPos: { args: ["ptr", "ptr", "i32", "i32", "i32", "i32", "u32"], returns: "i32" },
    SetForegroundWindow: { args: ["ptr"], returns: "i32" },
    SetWinEventHook: { args: ["u32", "u32", "ptr", "ptr", "u32", "u32", "u32"], returns: "ptr" },
    UnhookWinEvent: { args: ["ptr"], returns: "i32" },
    SetWindowsHookExW: { args: ["i32", "ptr", "ptr", "u32"], returns: "ptr" },
    UnhookWindowsHookEx: { args: ["ptr"], returns: "i32" },
    CallNextHookEx: { args: ["ptr", "i32", "u64", "ptr"], returns: "i64" },
    GetAsyncKeyState: { args: ["i32"], returns: "i16" },
    PeekMessageW: { args: ["ptr", "ptr", "u32", "u32", "u32"], returns: "i32" },
    TranslateMessage: { args: ["ptr"], returns: "i32" },
    DispatchMessageW: { args: ["ptr"], returns: "i64" },
  });
  const k = kernel.symbols;
  const u = user.symbols;
  const handles = new Map();
  const startups = new Map();
  const placements = new Map();
  const callbacks = [];
  const events = [];
  const inputs = [];
  const processId = new Uint32Array(1);
  const message = Buffer.alloc(48);
  let closed = false;
  let timer;
  let anchorHandle;
  let ownerHandle;
  let lastExternalWindow = null;
  let adjusting = false;
  let reportedFailure = false;
  let nextSweep = 0;
  let previousDpi;
  let initialPlacement;
  let placementFailed = false;
  const policy = new BrowserWindowPolicy(mode => emit({ type: "mode", mode }));
  const alive = handle => !!handle && k.WaitForSingleObject(handle, 0) === 258;
  const pid = hwnd => {
    processId[0] = 0;
    if (hwnd) u.GetWindowThreadProcessId(hwnd, ptr(processId));
    return processId[0];
  };
  const owned = hwnd => alive(handles.get(pid(hwnd)));
  function processes() {
    const snapshot = k.CreateToolhelp32Snapshot(2, 0);
    if (!snapshot || snapshot < 0 || snapshot > Number.MAX_SAFE_INTEGER) throw new Error("window_process_snapshot_failed");
    const entries = new Map();
    try {
      const entry = Buffer.alloc(568);
      entry.writeUInt32LE(entry.length);
      let valid = k.Process32FirstW(snapshot, ptr(entry));
      for (let count = 0; valid && count < 65536; count++) {
        entries.set(entry.readUInt32LE(8), { parent: entry.readUInt32LE(32),
          name: entry.subarray(44, 564).toString("utf16le").split("\0")[0].toLowerCase() });
        valid = k.Process32NextW(snapshot, ptr(entry));
      }
      return entries;
    } finally { k.CloseHandle(snapshot); }
  }
  function imageName(handle) {
    const buffer = Buffer.alloc(32768 * 2);
    const size = new Uint32Array([32768]);
    if (!k.QueryFullProcessImageNameW(handle, 0, ptr(buffer), ptr(size))) return "";
    return basename(buffer.subarray(0, size[0] * 2).toString("utf16le")).toLowerCase();
  }
  function windows() {
    const result = [];
    const seen = new Set();
    for (let hwnd = u.GetTopWindow(null); hwnd && !seen.has(hwnd) && result.length < 4096; hwnd = u.GetWindow(hwnd, 2)) {
      seen.add(hwnd);
      result.push(hwnd);
    }
    return result;
  }
  const rectAt = (buffer, offset) => [0, 4, 8, 12].map(index => buffer.readInt32LE(offset + index));
  function monitors() {
    const result = [];
    const callback = new JSCallback(monitor => {
      const info = Buffer.alloc(40);
      info.writeUInt32LE(info.length);
      if (u.GetMonitorInfoW(monitor, ptr(info))) result.push({ handle: monitor, bounds: rectAt(info, 4), work: rectAt(info, 20) });
      return 1;
    }, { args: ["ptr", "ptr", "ptr", "i64"], returns: "i32" });
    try {
      if (!u.EnumDisplayMonitors(null, null, callback.ptr, 0) || !result.length) throw new Error("window_monitor_unavailable");
      return result;
    } finally { callback.close(); }
  }
  function restoreWindows(ordered) {
    if (!startups.size || placementFailed) return;
    const displays = monitors();
    // Revalidate on display changes as well as before launch.
    startupPosition(displays);
    const anchor = ordered.find(hwnd => pid(hwnd) === anchorPid && u.IsWindowVisible(hwnd));
    const monitor = displays.find(item => item.handle === u.MonitorFromWindow(anchor || null, 1)) || displays[0];
    const scale = anchor ? u.GetDpiForWindow(anchor) / 96 : 1;
    for (const hwnd of ordered) {
      const browserPid = pid(hwnd);
      const startup = startups.get(browserPid);
      if (!startup || !owned(hwnd) || !u.IsWindowVisible(hwnd)) continue;
      let state = placements.get(hwnd);
      if (state?.browserPid !== browserPid) state = undefined;
      if (state?.ready) continue; // Never override a user's later resize/restore.
      const name = Buffer.alloc(128);
      const length = u.GetClassNameW(hwnd, ptr(name), 64);
      if (name.subarray(0, length * 2).toString("utf16le") !== "Chrome_WidgetWin_1") continue;
      const placement = Buffer.alloc(44);
      placement.writeUInt32LE(placement.length);
      const bounds = Buffer.alloc(16);
      if (!u.GetWindowPlacement(hwnd, ptr(placement)) || !u.GetWindowRect(hwnd, ptr(bounds))) {
        if (!u.IsWindow(hwnd) || !owned(hwnd)) continue;
        throw new Error("window_placement_read_failed");
      }
      if (!state) {
        const first = !startup.hwnd;
        if (first) startup.hwnd = hwnd;
        const iconic = u.IsIconic(hwnd);
        const current = rectAt(iconic ? placement : bounds, iconic ? 28 : 0);
        const offscreen = !displays.some(display => intersects(current, display.bounds));
        if (!first && !offscreen) {
          placements.set(hwnd, { ready: true, browserPid });
          continue;
        }
        state = { normal: restorePlacement(monitor, scale).normal, started: Date.now(), first, browserPid };
        placements.set(hwnd, state);
      }
      if (Date.now() - state.started > 3500) throw new Error("window_restore_timeout");
      // Do not move an ordinary visible window onscreen before minimizing it.
      if (policy.mode === "automatic" && !u.IsIconic(hwnd)) {
        if (!state.minimizing && !u.ShowWindowAsync(hwnd, 7)) throw new Error("window_minimize_failed");
        state.minimizing = true;
        continue;
      }
      const normal = rectAt(placement, 28);
      if (state.requested && normal.every((value, index) => Math.abs(value - state.normal[index]) <= 2)
        && (policy.mode !== "automatic" || u.IsIconic(hwnd))) {
        state.ready = true;
        if (state.first) startup.ready = true;
        continue;
      }
      // Async placement avoids blocking the hook pump on the browser's UI thread.
      // Offscreen automatic popups are minimized too; manual/paused new windows remain usable.
      placement.writeUInt32LE(4, 4); // WPF_ASYNCWINDOWPLACEMENT, clear persisted maximize/min-position flags.
      placement.writeUInt32LE(policy.mode === "automatic" ? 7 : 4, 8);
      state.normal.forEach((value, index) => placement.writeInt32LE(value, 28 + index * 4));
      if (!u.SetWindowPlacement(hwnd, ptr(placement))) throw new Error("window_restore_failed");
      state.requested = true;
    }
  }
  function failPlacement(error) {
    if (placementFailed) return;
    placementFailed = true;
    policy.setMode("manual");
    emit({ type: "fatal", code: /^window_[a-z_]+$/.test(error.message) ? error.message : "window_restore_failed" });
  }
  function foreground() {
    const hwnd = u.GetForegroundWindow();
    const browser = owned(hwnd);
    policy.foreground(browser);
    if (hwnd && !browser) lastExternalWindow = hwnd;
    return hwnd;
  }
  function enforce() {
    if (closed || adjusting || !alive(anchorHandle) || !alive(ownerHandle)) return;
    const front = foreground();
    const ordered = windows();
    // Recover newly created offscreen windows even after pause/manual takeover.
    // This does not reapply z-order or placement to previously prepared windows.
    try { restoreWindows(ordered); } catch (error) { failPlacement(error); return; }
    if (policy.mode !== "automatic") return;
    const anchor = ordered.find(hwnd => pid(hwnd) === anchorPid && u.IsWindowVisible(hwnd) && !u.IsIconic(hwnd));
    if (!anchor) return;
    const anchorIndex = ordered.indexOf(anchor);
    adjusting = true;
    try {
      for (let index = anchorIndex - 1; index >= 0; index--) {
        const hwnd = ordered[index];
        if (!policy.shouldLower({ owned: owned(hwnd), anchorVisible: true, aboveAnchor: true })) continue;
        // 不改大小/位置、不激活、不改变 owner 的层级；也覆盖尚未显示的顶层窗口。
        if (!u.SetWindowPos(hwnd, anchor, 0, 0, 0, 0, 0x0010 | 0x0001 | 0x0002 | 0x0200 | 0x4000) && !reportedFailure) {
          reportedFailure = true;
          emit({ type: "warning", code: "window_position_failed" });
        }
      }
      if (owned(front) && lastExternalWindow && pid(lastExternalWindow) === anchorPid && u.IsWindow(lastExternalWindow)) {
        u.SetForegroundWindow(lastExternalWindow);
      }
    } finally { adjusting = false; }
  }
  function input(code, parameter, address, mouse) {
    try {
      if (code >= 0 && address && policy.mode === "automatic") {
        const event = Number(parameter);
        const data = Buffer.from(toArrayBuffer(address, 0, mouse ? 32 : 24));
        if (mouse && [0x0201, 0x0204, 0x0207, 0x020b].includes(event)) {
          const hwnd = u.GetAncestor(u.WindowFromPoint(data.readBigInt64LE(0)), 2);
          const name = Buffer.alloc(512);
          const length = hwnd ? u.GetClassNameW(hwnd, ptr(name), 256) : 0;
          const shell = /^(Shell_TrayWnd|Shell_SecondaryTrayWnd|TaskListThumbnailWnd|MultitaskingViewFrame|XamlExplorerHostIslandWindow)$/.test(name.subarray(0, length * 2).toString("utf16le"));
          policy.input({ browser: owned(hwnd), switcher: shell, injected: !!(data.readUInt32LE(12) & 1) });
        } else if (!mouse && [0x0100, 0x0104].includes(event)) {
          const key = data.readUInt32LE(0);
          const alt = !!(data.readUInt32LE(8) & 0x20);
          const win = u.GetAsyncKeyState(0x5b) < 0 || u.GetAsyncKeyState(0x5c) < 0;
          policy.input({ browser: owned(u.GetForegroundWindow()),
            switcher: (alt && [9, 27].includes(key)) || (win && (key === 9 || (key >= 0x30 && key <= 0x39))),
            injected: !!(data.readUInt32LE(8) & 0x10) });
        }
      }
    } catch { policy.setMode("manual"); }
    return u.CallNextHookEx(null, code, parameter, address);
  }
  function close() {
    if (closed) return;
    closed = true;
    clearInterval(timer);
    for (const hook of inputs) u.UnhookWindowsHookEx(hook);
    for (const hook of events) u.UnhookWinEvent(hook);
    for (const callback of callbacks) callback.close();
    for (const handle of handles.values()) k.CloseHandle(handle);
    if (anchorHandle) k.CloseHandle(anchorHandle);
    if (ownerHandle) k.CloseHandle(ownerHandle);
    if (previousDpi) u.SetThreadDpiAwarenessContext(previousDpi);
    user.close();
    kernel.close();
  }
  try {
    previousDpi = u.SetThreadDpiAwarenessContext(-4); // Per-monitor v2; coordinates below are physical pixels.
    if (!previousDpi) throw new Error("window_dpi_unavailable");
    initialPlacement = startupPosition(monitors());
    const entries = processes();
    const appNames = ["capcut.exe", "jianyingpro.exe"];
    if (!anchorPid) {
      for (let ancestor = ownerPid, depth = 0; ancestor && depth < 16; depth++) {
        const entry = entries.get(ancestor);
        if (appNames.includes(entry?.name)) { anchorPid = ancestor; break; }
        ancestor = entry?.parent;
      }
    }
    if (!Number.isInteger(anchorPid) || !appNames.includes(entries.get(anchorPid)?.name)) throw new Error("window_anchor_unavailable");
    anchorHandle = k.OpenProcess(0x101000, 0, anchorPid);
    ownerHandle = k.OpenProcess(0x101000, 0, ownerPid);
    if (!alive(anchorHandle) || !alive(ownerHandle) || !appNames.includes(imageName(anchorHandle))) throw new Error("window_owner_unavailable");
    const eventCallback = new JSCallback((_hook, event, hwnd, objectId, childId) => {
      try {
        if (!closed && hwnd && objectId === 0 && childId === 0) {
          if (event === 0x8001) placements.delete(hwnd);
          if (event === 3) foreground();
          if (owned(hwnd) || pid(hwnd) === anchorPid) enforce();
        }
      } catch { policy.setMode("manual"); }
    }, { args: ["ptr", "u32", "ptr", "i32", "i32", "u32", "u32"], returns: "void" });
    callbacks.push(eventCallback);
    for (const [low, high] of [[3, 3], [0x8000, 0x8003], [0x8004, 0x8004]]) {
      const hook = u.SetWinEventHook(low, high, null, eventCallback.ptr, 0, 0, 0);
      if (!hook) throw new Error("window_event_hook_failed");
      events.push(hook);
    }
    for (const [kind, mouse] of [[13, false], [14, true]]) {
      const callback = new JSCallback((code, parameter, address) => input(code, parameter, address, mouse),
        { args: ["i32", "u64", "ptr"], returns: "i64" });
      callbacks.push(callback);
      const hook = u.SetWindowsHookExW(kind, callback.ptr, k.GetModuleHandleW(null), 0);
      if (!hook) throw new Error("window_input_hook_failed");
      inputs.push(hook);
    }
    lastExternalWindow = u.GetForegroundWindow();
    timer = setInterval(() => {
      if (!alive(ownerHandle) || !alive(anchorHandle)) { close(); emit({ type: "owner-exited" }); return; }
      for (let count = 0; count < 256 && u.PeekMessageW(ptr(message), null, 0, 0, 1); count++) {
        u.TranslateMessage(ptr(message));
        u.DispatchMessageW(ptr(message));
      }
      if (Date.now() >= nextSweep) { nextSweep = Date.now() + 100; enforce(); }
    }, 10);
    return {
      placement: initialPlacement,
      register(browserPid) {
        if (closed || !Number.isInteger(browserPid) || processes().get(browserPid)?.parent !== ownerPid) throw new Error("window_browser_owner_mismatch");
        if (alive(handles.get(browserPid))) return;
        if (handles.has(browserPid)) k.CloseHandle(handles.get(browserPid));
        const handle = k.OpenProcess(0x101000, 0, browserPid);
        if (!alive(handle) || !["chrome.exe", "msedge.exe"].includes(imageName(handle))) {
          if (handle) k.CloseHandle(handle);
          throw new Error("window_browser_identity_failed");
        }
        handles.set(browserPid, handle);
        startups.set(browserPid, {});
        enforce();
      },
      async created(browserPid) {
        const startup = startups.get(browserPid);
        if (!startup) throw new Error("window_browser_owner_mismatch");
        const deadline = Date.now() + 4000;
        while (!closed && !placementFailed && alive(handles.get(browserPid)) && Date.now() < deadline) {
          enforce();
          if (startup.ready && u.IsWindow(startup.hwnd)) {
            if (policy.mode !== "automatic" || u.IsIconic(startup.hwnd)) return;
            // Initialization must not finish on a viewport-induced restore.
            const state = placements.get(startup.hwnd);
            if (state) { state.ready = false; state.minimizing = false; state.started = Date.now(); startup.ready = false; }
          }
          await new Promise(resolve => setTimeout(resolve, 20));
        }
        throw new Error("window_restore_failed");
      },
      setMode(mode) { policy.setMode(mode); enforce(); },
      close,
    };
  } catch (error) { close(); throw error; }
}

if (import.meta.main) {
  let controller;
  const send = message => { if (process.connected) process.send(message); };
  process.on("message", async message => {
    try {
      let result;
      if (message.type === "init" && !controller) {
        controller = createBrowserWindowController({ ownerPid: process.ppid, anchorPid: message.anchorPid,
          emit: event => { send(event); if (event.type === "owner-exited") process.exit(0); } });
        result = controller.placement;
      } else if (message.type === "register") controller.register(message.pid);
      else if (message.type === "created") await controller.created(message.pid);
      else if (message.type === "mode") controller.setMode(message.mode);
      else throw new Error("window_message_invalid");
      send({ type: "ack", id: message.id, result });
    } catch (error) {
      send({ type: "ack", id: message?.id, error: /^window_[a-z_]+$/.test(error.message) ? error.message : "window_controller_failed" });
    }
  });
  const stop = () => { controller?.close(); process.exit(0); };
  process.once("disconnect", stop);
  process.once("SIGTERM", stop);
}
