#!/usr/bin/env node
/**
 * render_cover.js — Render cover.html → cover.pdf via Playwright.
 *
 * Usage:
 *   node render_cover.js --input cover.html --out cover.pdf
 *   node render_cover.js --input cover.html --out cover.pdf --wait 1200
 *
 * Exit codes: 0 success, 1 bad args, 2 dependency missing, 3 render error
 */

const path = require("path");
const fs   = require("fs");
const childProcess = require("child_process");
const { createRequire } = require("module");
let playwrightCLI;

function usage() {
  console.error("Usage: node render_cover.js --input <file.html> --out <file.pdf> [--wait <ms>]");
  process.exit(1);
}

// ── Arg parsing ────────────────────────────────────────────────────────────────
const args = process.argv.slice(2);
let inputFile = null, outFile = null, waitMs = 800;

for (let i = 0; i < args.length; i++) {
  if (args[i] === "--input" && args[i + 1]) { inputFile = args[++i]; }
  else if (args[i] === "--out"   && args[i + 1]) { outFile   = args[++i]; }
  else if (args[i] === "--wait"  && args[i + 1]) { waitMs    = parseInt(args[++i], 10); }
}

if (!inputFile || !outFile) usage();
if (!fs.existsSync(inputFile)) {
  console.error(JSON.stringify({ status: "error", error: `File not found: ${inputFile}` }));
  process.exit(1);
}

function runtimeRoot() {
  if (process.env.ARTIFACT_NODE_DEPS_DIR) {
    return path.resolve(process.env.ARTIFACT_NODE_DEPS_DIR);
  }
  if (process.env.ARTIFACT_RUNTIME_ROOT) {
    return path.join(path.resolve(process.env.ARTIFACT_RUNTIME_ROOT), "node");
  }
  const skillRoot = path.resolve(__dirname, "..");
  const localRoot = path.join(skillRoot, ".runtime", "node");
  try {
    fs.mkdirSync(localRoot, { recursive: true });
    fs.accessSync(localRoot, fs.constants.W_OK);
    return localRoot;
  } catch (_) {
    const cacheBase = process.env.LOCALAPPDATA || process.env.XDG_CACHE_HOME ||
      path.join(require("os").homedir(), ".cache");
    return path.join(cacheBase, "pdf-skill", "runtime", "node");
  }
}

function npmCommand(root) {
  if (process.env.ARTIFACT_NPM) return process.env.ARTIFACT_NPM;
  const nodeDir = path.dirname(process.execPath);
  const sibling = path.join(nodeDir, process.platform === "win32" ? "npm.cmd" : "npm");
  if (fs.existsSync(sibling)) return sibling;
  return "npm";
}

function installAllowed() {
  return ["1", "true", "yes"].includes(
    String(process.env.ARTIFACT_ALLOW_INSTALL || "").toLowerCase()
  );
}

function run(cmd, args, cwd) {
  childProcess.execFileSync(cmd, args, {
    cwd,
    timeout: Number(process.env.ARTIFACT_TOOL_TIMEOUT_MS || 120000),
    shell: process.platform === "win32",
    stdio: ["ignore", "inherit", "inherit"],
    env: process.env,
  });
}

function existingPlaywright(req) {
  let entry;
  try { entry = req.resolve("playwright"); }
  catch (e) {
    if (e.code === "MODULE_NOT_FOUND") return null;
    throw e;
  }
  // Resolve the CLI beside the actual loaded package; it may be outside root.
  playwrightCLI = path.join(path.dirname(entry), "cli.js");
  try { return req("playwright"); }
  catch (e) {
    console.error(JSON.stringify({
      status: "error",
      error: "Installed Playwright could not be loaded",
      detail: String(e && e.message ? e.message : e)
    }));
    // Keep an unavailable optional cover dependency eligible for body-only
    // output, without installing over the selected existing package.
    process.exit(2);
  }
}

function installPlaywright(root) {
  if (process.versions.bun) {
    run(process.execPath, ["add", "playwright"], root);
  } else {
    run(npmCommand(root), ["install", "--no-audit", "--no-fund", "playwright"], root);
  }
}

// ── Playwright loader ────────────────────────────────────────────────────────
function loadPlaywright() {
  const root = runtimeRoot();
  if (!process.env.PLAYWRIGHT_BROWSERS_PATH) {
    process.env.PLAYWRIGHT_BROWSERS_PATH = path.join(root, "browsers");
  }
  const runtimeRequire = createRequire(path.join(root, "package.json"));
  const installed = existingPlaywright(runtimeRequire) || existingPlaywright(require);
  if (installed) return installed;

  if (!installAllowed()) {
    console.error(JSON.stringify({
      status: "error",
      error: "Playwright is not installed",
      code: "INSTALL_APPROVAL_REQUIRED",
      hint: "Ask the user for approval, then set ARTIFACT_ALLOW_INSTALL=1 and retry.",
      install_command: process.versions.bun
        ? `${process.execPath} add playwright`
        : `${npmCommand(root)} install --no-audit --no-fund playwright`
    }));
    process.exit(2);
  }

  fs.mkdirSync(root, { recursive: true });
  const packageJson = path.join(root, "package.json");
  if (!fs.existsSync(packageJson)) {
    fs.writeFileSync(packageJson, JSON.stringify({ private: true }, null, 2));
  }
  try {
    installPlaywright(root);
  } catch (e) {
    console.error(JSON.stringify({
      status: "error",
      error: "Playwright installation failed or timed out",
      code: "INSTALL_TIMEOUT_OR_ERROR",
      detail: String(e && e.message ? e.message : e),
      hint: "Retry with a working network or increase ARTIFACT_TOOL_TIMEOUT_MS"
    }));
    process.exit(2);
  }

  const loaded = existingPlaywright(runtimeRequire);
  if (!loaded) throw new Error("Playwright still unavailable after installation");
  return loaded;
}

function installChromiumIfPossible() {
  const root = runtimeRoot();
  if (!playwrightCLI || !fs.existsSync(playwrightCLI)) return false;
  if (!installAllowed()) {
    console.error(JSON.stringify({
      status: "error",
      error: "Chromium is not installed",
      code: "INSTALL_APPROVAL_REQUIRED",
      hint: "Ask the user for approval, then set ARTIFACT_ALLOW_INSTALL=1 and retry.",
      install_command: `${process.execPath} ${playwrightCLI} install chromium`
    }));
    return false;
  }
  run(process.execPath, [playwrightCLI, "install", "chromium"], root);
  return true;
}

// ── Main ───────────────────────────────────────────────────────────────────────
(async () => {
  const { chromium } = loadPlaywright();

  let browser;
  try {
    const launchOptions = {};
    const chromiumPath = process.env.ARTIFACT_CHROMIUM;
    if (chromiumPath) {
      launchOptions.executablePath = chromiumPath;
    }
    browser = await chromium.launch(launchOptions);
  } catch (e) {
    const missingBrowser = /Executable doesn['’]t exist at/.test(String(e && e.message || e));
    if (missingBrowser && !process.env.ARTIFACT_CHROMIUM) {
      try {
        installChromiumIfPossible();
        browser = await chromium.launch({});
      } catch (_) {
        browser = null;
      }
    }
    if (!browser) {
      console.error(JSON.stringify({
        status: "error",
        error: "Chromium launch failed",
        detail: String(e && e.message ? e.message : e),
        hint: "Set ARTIFACT_CHROMIUM or allow Playwright to install Chromium"
      }));
      // Preserve the existing optional-cover launch-failure fallback. The
      // diagnostic above stays visible; only a missing binary may install.
      process.exit(2);
    }
  }

  try {
    const page = await browser.newPage();
    const fileUrl = "file://" + path.resolve(inputFile);
    await page.goto(fileUrl);
    await page.waitForTimeout(waitMs);   // let CSS + any JS settle

    await page.pdf({
      path:            outFile,
      width:           "794px",
      height:          "1123px",
      printBackground: true,
    });

    await browser.close();

    // Basic sanity: output file must exist and be > 5 KB
    const stat = fs.statSync(outFile);
    if (stat.size < 5000) {
      console.error(JSON.stringify({
        status: "error",
        error: "Output PDF is suspiciously small — cover may be blank",
        hint:  "Check cover.html for render errors"
      }));
      process.exit(3);
    }

    console.log(JSON.stringify({
      status: "ok",
      out:    outFile,
      size_kb: Math.round(stat.size / 1024),
    }));

  } catch (e) {
    if (browser) await browser.close().catch(() => {});
    console.error(JSON.stringify({ status: "error", error: String(e) }));
    process.exit(3);
  }
})();
