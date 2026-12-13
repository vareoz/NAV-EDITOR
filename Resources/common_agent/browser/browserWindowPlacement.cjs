const startupSize = { width: 1280, height: 800 };
const intersects = (a, b) => a[0] < b[2] && a[2] > b[0] && a[1] < b[3] && a[3] > b[1];
const contains = (a, b) => b[0] >= a[0] && b[1] >= a[1] && b[2] <= a[2] && b[3] <= a[3];

function startupPosition(monitors) {
  // Chromium interprets this in DIP; Windows can clamp negative physical coordinates.
  // Reserve an envelope for up to 8x scaling plus frame/minimum-size adjustments.
  // Reject unusual monitor layouts instead of placing a window over another display.
  const envelope = [-32768, -32768, -16000, -16000];
  if (!monitors.length || monitors.some(m => intersects(envelope, m.bounds))) throw new Error("window_offscreen_unavailable");
  return { x: -32000, y: -32000, ...startupSize };
}

function restorePlacement(monitor, scale = 1) {
  if (!Number.isFinite(scale) || scale < 1 || scale > 8) throw new Error("window_dpi_unsupported");
  const { bounds, work } = monitor;
  const width = Math.min(Math.round(startupSize.width * scale), work[2] - work[0]);
  const height = Math.min(Math.round(startupSize.height * scale), work[3] - work[1]);
  if (width <= 0 || height <= 0) throw new Error("window_monitor_unavailable");
  const left = work[0] + Math.floor((work[2] - work[0] - width) / 2);
  const top = work[1] + Math.floor((work[3] - work[1] - height) / 2);
  const offsetX = work[0] - bounds[0];
  const offsetY = work[1] - bounds[1];
  return {
    screen: [left, top, left + width, top + height],
    normal: [left - offsetX, top - offsetY, left + width - offsetX, top + height - offsetY],
  };
}

function startupArguments(args, placement) {
  if (!placement || args.some(arg => arg.startsWith("--headless"))) return args;
  return [...args.filter(arg => !/^--window-(position|size)(=|$)/.test(arg)),
    `--window-position=${placement.x},${placement.y}`, `--window-size=${placement.width},${placement.height}`];
}

module.exports = { startupPosition, restorePlacement, startupArguments, intersects, contains };
