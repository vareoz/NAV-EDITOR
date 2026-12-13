class BrowserWindowPolicy {
  constructor(changed, now = Date.now) {
    this.changed = changed;
    this.now = now;
    this.mode = "automatic";
    this.switchUntil = 0;
  }

  setMode(mode) {
    if (!["automatic", "paused", "manual"].includes(mode)) throw new Error("invalid_window_mode");
    this.switchUntil = 0;
    if (this.mode === mode) return;
    this.mode = mode;
    this.changed(mode);
  }

  input({ browser, switcher, injected }) {
    if (injected || this.mode !== "automatic") return;
    if (browser) this.setMode("manual");
    else this.switchUntil = switcher ? this.now() + 1500 : 0;
  }

  foreground(browser) {
    if (browser && this.mode === "automatic" && this.switchUntil > this.now()) this.setMode("manual");
  }

  shouldLower({ owned, anchorVisible, aboveAnchor }) {
    return this.mode === "automatic" && owned && anchorVisible && aboveAnchor;
  }
}

module.exports = { BrowserWindowPolicy };
