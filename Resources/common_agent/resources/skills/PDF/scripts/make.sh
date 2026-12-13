#!/usr/bin/env bash
# make.sh — pdf unified CLI
# Usage: bash make.sh <command> [options]
#
# Commands:
#   check [--for extract]          Verify all or operation-specific dependencies
#   fix                            Explain missing bundled dependencies
#   run   --title T --type TYPE    Full pipeline → output.pdf
#         --out FILE               Output path (default: output.pdf)
#         --author A --date D
#         --subtitle S
#         --abstract A             Optional abstract text for cover
#         --cover-image URL        Optional cover image URL/path
#         --content FILE           Path to content.json (optional)
#   demo                           Build a full-featured demo to demo.pdf
#
# Document types:
#   report proposal resume portfolio academic general
#   minimal stripe diagonal frame editorial
#   magazine darkroom terminal poster
#
# Content block types:
#   h1 h2 h3 body bullet numbered callout table
#   image figure code math chart flowchart bibliography
#   divider caption pagebreak spacer
#
# Exit codes: 0 success, 1 usage error, 2 dep missing, 3 runtime error

set -euo pipefail
# Python imports may otherwise try to cache bytecode in a read-only host
# interpreter or installed skill. Keep every child Python process read-only
# during discovery, dependency probes and PDF operations.
export PYTHONDONTWRITEBYTECODE=1
SCRIPTS="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# Explicit ARTIFACT_* values always win. When they are absent, the runtime is
# auto-discovered from common host locations (resolve_runtime below): the Agent
# Bash tool uses a sandboxed PATH without Homebrew and the product may not ship
# an artifact runtime, so probing is what makes the skill work out of the box.
PY="${ARTIFACT_PYTHON:-}"
NODE="${ARTIFACT_NODE:-}"
BIN_DIR="${ARTIFACT_BIN_DIR:-}"
SOFFICE="${ARTIFACT_SOFFICE:-}"
NODE_BIN_DIR=""
BOOTSTRAP_GUIDANCE_PRINTED=false
ALLOW_INSTALL="${ARTIFACT_ALLOW_INSTALL:-}"

# ── Colour helpers ─────────────────────────────────────────────────────────────
red()    { printf '\033[0;31m%s\033[0m\n' "$*"; }
green()  { printf '\033[0;32m%s\033[0m\n' "$*"; }
yellow() { printf '\033[0;33m%s\033[0m\n' "$*"; }
bold()   { printf '\033[1m%s\033[0m\n' "$*"; }

# ── Runtime auto-discovery ────────────────────────────────────────────────────
# Host locations probed (in order) for a tool missing from the sandbox PATH.
WINDOWS_PROGRAMFILES="${PROGRAMFILES:-}"
WINDOWS_LOCALAPPDATA="${LOCALAPPDATA:-}"
if command -v cygpath >/dev/null 2>&1; then
  [ -z "$WINDOWS_PROGRAMFILES" ] || \
    WINDOWS_PROGRAMFILES="$(cygpath -u "$WINDOWS_PROGRAMFILES" 2>/dev/null || printf '%s' "$WINDOWS_PROGRAMFILES")"
  [ -z "$WINDOWS_LOCALAPPDATA" ] || \
    WINDOWS_LOCALAPPDATA="$(cygpath -u "$WINDOWS_LOCALAPPDATA" 2>/dev/null || printf '%s' "$WINDOWS_LOCALAPPDATA")"
fi
CANDIDATE_DIRS=(
  /opt/homebrew/bin                  # Apple Silicon Homebrew
  /usr/local/bin                     # Intel Homebrew / manual installs
  /Applications/LibreOffice.app/Contents/MacOS
  /usr/bin
  /bin
  /opt/anaconda3/bin
  "$HOME/miniconda3/bin"
  "$HOME/anaconda3/bin"
  "$HOME/miniforge3/bin"
  "$HOME/.local/bin"
  "$HOME/AppData/Local/Programs/Python/Python313"
  "$HOME/AppData/Local/Programs/Python/Python312"
  "$HOME/AppData/Local/Programs/Python/Python311"
  "$HOME/AppData/Local/Programs/Python/Python310"
  "${WINDOWS_PROGRAMFILES:-}/nodejs"
  "${WINDOWS_LOCALAPPDATA:-}/Programs/nodejs"
)

_python_is_version_ok() {
  "$1" -c 'import sys; raise SystemExit(0 if sys.version_info >= (3, 10) else 1)' \
    >/dev/null 2>&1
}

discover_python() {
  # Prefer a new-enough python3 already visible on PATH.
  local p
  if p="$(command -v python3 2>/dev/null)" && _python_is_version_ok "$p"; then
    printf '%s\n' "$p"; return 0
  fi
  local dir name
  for dir in "${CANDIDATE_DIRS[@]}"; do
    [ -d "$dir" ] || continue
    for name in python3.13 python3.12 python3.11 python3.10 python3; do
      if [ -x "$dir/$name" ] && _python_is_version_ok "$dir/$name"; then
        printf '%s\n' "$dir/$name"; return 0
      fi
    done
  done
  return 1
}

discover_node() {
  local p
  if p="$(command -v node 2>/dev/null)"; then printf '%s\n' "$p"; return 0; fi
  local dir
  for dir in "${CANDIDATE_DIRS[@]}"; do
    [ -x "$dir/node" ] && { printf '%s\n' "$dir/node"; return 0; }
  done
  # Preserve ordinary Node preference; Bun is a compatible fallback when
  # the CapCut Bash sandbox cannot find an installed Node runtime.
  if p="$(command -v bun 2>/dev/null)"; then printf '%s\n' "$p"; return 0; fi
  if [ -n "${COMMON_AGENT_BUN_PATH:-}" ] && [ -x "$COMMON_AGENT_BUN_PATH" ]; then
    printf '%s\n' "$COMMON_AGENT_BUN_PATH"; return 0
  fi
  if [ -n "${COMMON_AGENT_EXEC_PATH:-}" ]; then
    local bundled_bun="$(dirname "$COMMON_AGENT_EXEC_PATH")/../Frameworks/bun"
    if [ -x "$bundled_bun" ]; then printf '%s\n' "$bundled_bun"; return 0; fi
  fi
  return 1
}

discover_poppler_dir() {
  # Both binaries already visible on PATH?
  local a b
  if a="$(command -v pdftoppm 2>/dev/null)" && b="$(command -v pdfinfo 2>/dev/null)"; then
    printf '%s\n' "$(dirname "$a")"; return 0
  fi
  local dir
  for dir in "${CANDIDATE_DIRS[@]}"; do
    if [ -x "$dir/pdftoppm" ] && [ -x "$dir/pdfinfo" ]; then
      printf '%s\n' "$dir"; return 0
    fi
  done
  return 1
}

discover_soffice() {
  local p skill_root
  skill_root="$(cd "$SCRIPTS/.." && pwd)"
  for p in \
    "$skill_root/.runtime/office/bin/soffice" \
    "$skill_root/.runtime/office/bin/soffice.exe" \
    "$skill_root/.runtime/office/program/soffice" \
    "$skill_root/.runtime/office/program/soffice.exe"; do
    if [ -x "$p" ]; then
      printf '%s\n' "$p"; return 0
    fi
  done
  if [[ -n "${ARTIFACT_RUNTIME_ROOT:-}" ]]; then
    for p in \
      "$ARTIFACT_RUNTIME_ROOT/office/bin/soffice" \
      "$ARTIFACT_RUNTIME_ROOT/office/bin/soffice.exe" \
      "$ARTIFACT_RUNTIME_ROOT/office/program/soffice" \
      "$ARTIFACT_RUNTIME_ROOT/office/program/soffice.exe" \
      "$ARTIFACT_RUNTIME_ROOT/bin/soffice"; do
      if [ -x "$p" ]; then
        printf '%s\n' "$p"; return 0
      fi
    done
  fi
  if p="$(command -v soffice 2>/dev/null)"; then
    printf '%s\n' "$p"; return 0
  fi
  if p="$(command -v libreoffice 2>/dev/null)"; then
    printf '%s\n' "$p"; return 0
  fi
  local dir name
  for dir in "${CANDIDATE_DIRS[@]}"; do
    [ -d "$dir" ] || continue
    for name in soffice soffice.exe libreoffice libreoffice.exe; do
      if [ -x "$dir/$name" ]; then
        printf '%s\n' "$dir/$name"; return 0
      fi
    done
  done
  return 1
}

resolve_runtime() {
  # Only auto-discover what the user/product did not explicitly provide.
  [ -n "$PY" ]      || PY="$(discover_python || true)"
  [ -n "$NODE" ]    || NODE="$(discover_node || true)"
  [ -n "$BIN_DIR" ] || BIN_DIR="$(discover_poppler_dir || true)"
  [ -n "$SOFFICE" ] || SOFFICE="$(discover_soffice || true)"
  # Bare command names as last resort so the check reports clean "not found".
  PY="${PY:-python3}"
  NODE="${NODE:-node}"
  # Directory holding the resolved node: render_cover.js shells out to npm and
  # `playwright install`, which must find node/npm even though the sandbox PATH
  # omits their directory.
  case "$NODE" in
    /*) NODE_BIN_DIR="$(dirname "$NODE")" ;;
    *)  NODE_BIN_DIR="" ;;
  esac
  export ARTIFACT_PYTHON="$PY"
  if [[ "$PY" == */* ]]; then
    export PATH="$(dirname "$PY"):$PATH"
  fi
}

soffice_available() {
  if [[ "$SOFFICE" == */* ]]; then
    [ -x "$SOFFICE" ]
  else
    [ -n "$SOFFICE" ] && command -v "$SOFFICE" >/dev/null 2>&1
  fi
}

print_word_guidance() {
  yellow "  Word conversion requires LibreOffice's soffice executable."
  yellow "  macOS: brew install --cask libreoffice"
  yellow "  Linux: install the libreoffice package with the system package manager."
  yellow "  Windows/Git Bash: install LibreOffice, then set ARTIFACT_SOFFICE to soffice.exe."
  yellow "  Managed runtime: set ARTIFACT_SOFFICE to the absolute soffice path."
  yellow "  Then rerun the same word2pdf command."
  print_dependency_recovery_contract
}

python_version_supported() {
  _python_is_version_ok "$PY"
}

python_packages_available() {
  PYTHONPATH="$SCRIPTS${PYTHONPATH:+:$PYTHONPATH}" "$PY" -c '
from runtime_deps import _add_runtime_dir, _runtime_dir
_add_runtime_dir(_runtime_dir())
import reportlab, pypdf, pdfplumber
' >/dev/null 2>&1
}

python_module_available() {
  local module="$1"
  PYTHONPATH="$SCRIPTS${PYTHONPATH:+:$PYTHONPATH}" "$PY" -c "
from runtime_deps import _add_runtime_dir, _runtime_dir
_add_runtime_dir(_runtime_dir())
import $module
" >/dev/null 2>&1
}

install_allowed() {
  case "$ALLOW_INSTALL" in
    1|true|TRUE|yes|YES) return 0 ;;
    *) return 1 ;;
  esac
}

print_approved_rerun() {
  yellow "RERUN_SAME_PDF_COMMAND_WITH=ARTIFACT_ALLOW_INSTALL=1"
  yellow "  After approval, rerun the exact PDF skill command you just ran"
  yellow "  with ARTIFACT_ALLOW_INSTALL=1 prefixed to it."
  yellow "  Preserve any ARTIFACT_* variables from the original invocation."
}

require_base_python_packages() {
  if python_version_supported && python_packages_available; then
    return 0
  fi
  yellow "DEPENDENCY_ACTION_REQUIRED=1"
  yellow "INSTALL_APPROVAL_REQUIRED=1"
  yellow "  PDF creation/editing requires Python packages: reportlab, pypdf, pdfplumber."
  yellow "  Ask the user for approval before installing or downloading anything."
  print_approved_rerun
  print_dependency_recovery_contract
  return 2
}

poppler_bin() {
  local name="$1"
  if [[ -n "$BIN_DIR" ]]; then
    if [[ -x "$BIN_DIR/$name" ]]; then
      printf '%s\n' "$BIN_DIR/$name"
      return 0
    fi
    return 1
  elif command -v "$name" &>/dev/null; then
    command -v "$name"
  else
    return 1
  fi
}

print_poppler_guidance() {
  yellow "  Poppler is required for final visual QA (pdftoppm and pdfinfo)."
  yellow "  macOS: brew install poppler"
  yellow "  Linux: install the poppler-utils package with your system package manager."
  yellow "  Windows/Git Bash: install Poppler, then set ARTIFACT_BIN_DIR to the directory containing pdftoppm.exe and pdfinfo.exe."
  yellow "  Managed runtime: set ARTIFACT_BIN_DIR to the directory containing both binaries."
  yellow "  Then rerun: bash scripts/make.sh check"
}

print_python_guidance() {
  yellow "  Python 3.10+ is required for this skill."
  yellow "  macOS/Homebrew: brew install python@3.13"
  yellow "  macOS/Windows: install Python 3.11+ from python.org"
  yellow "  Debian/Ubuntu: install python3.11 and python3.11-venv with the system package manager"
  yellow "  Managed runtime: set ARTIFACT_PYTHON to a writable Python 3.10+ interpreter."
  yellow "  Then rerun: bash scripts/make.sh check"
  print_macos_bootstrap_guidance
}

print_dependency_recovery_contract() {
  yellow "DEPENDENCY_ACTION_REQUIRED=1"
  yellow "INSTALL_APPROVAL_REQUIRED=1"
  yellow "USER_DECISION_REQUIRED=1"
  yellow "  Ask the user: \"The PDF runtime is missing or outdated. May I guide you"
  yellow "  through downloading/upgrading the listed dependencies?\""
  yellow "  Do not download, install, or upgrade anything until the user explicitly agrees."
  yellow "  Do not set ARTIFACT_ALLOW_INSTALL=1 without that approval."
  yellow "  Do not replace the PDF task with an upload, screenshot, or text fallback."
  yellow "  Report every missing dependency and the exact command printed above."
  yellow "  After the user completes installation, rerun this same check."
  yellow "  Continue the original PDF operation only after check exits 0."
}

print_optional_dependency_guidance() {
  yellow "  Optional capabilities are unavailable; do not silently install them:"
  yellow "    Rendered cover: Node.js 18+ and Playwright Chromium"
  yellow "    Word to PDF: LibreOffice soffice"
  yellow "    Charts, math, flowcharts: Python package matplotlib"
  yellow "  Ask whether the user needs each capability before suggesting its download."
  yellow "  macOS optional commands:"
  yellow "    brew install node"
  yellow "    brew install --cask libreoffice"
  if python_version_supported; then
    yellow "    For Python-only optional packages, approve and rerun the original make.sh command."
  else
    yellow "    Install/configure Python 3.10+ first, then install matplotlib in the selected skill runtime."
  fi
  yellow "  Windows optional commands:"
  yellow "    winget install OpenJS.NodeJS.LTS"
  yellow "    winget install TheDocumentFoundation.LibreOffice"
    yellow "    Use the runtime-scoped helper command above with ARTIFACT_PYTHON."
}

print_macos_bootstrap_guidance() {
  if $BOOTSTRAP_GUIDANCE_PRINTED; then
    return
  fi
  BOOTSTRAP_GUIDANCE_PRINTED=true
  yellow "  One-shot macOS setup (run from the PDF skill directory):"
  yellow "    brew install python@3.13 node poppler"
  yellow "    export ARTIFACT_PYTHON=\"\$(brew --prefix python@3.13)/bin/python3.13\""
  yellow "    export ARTIFACT_NODE=\"\$(brew --prefix node)/bin/node\""
  yellow "    export ARTIFACT_NPM=\"\$(brew --prefix node)/bin/npm\""
  yellow "    export ARTIFACT_BIN_DIR=\"\$(brew --prefix poppler)/bin\""
  yellow "    bash scripts/make.sh check"
}

print_windows_bootstrap_guidance() {
  yellow "  One-shot Windows setup (run in PowerShell, then reopen Git Bash/WSL):"
  yellow "    winget install Python.Python.3.13"
  yellow "    winget install oschwartz10612.Poppler"
  yellow "  Then set ARTIFACT_PYTHON to Python 3.10+ and ARTIFACT_BIN_DIR to Poppler's bin directory."
  yellow "  Rerun: bash scripts/make.sh check"
}

# ── check ──────────────────────────────────────────────────────────────────────
cmd_check() {
  local ok=true optional_missing=false python_setup_failed=false scope="all"
  if [[ $# -gt 0 ]]; then
    if [[ "$1" == "--for" && "${2:-}" == "extract" && $# -eq 2 ]]; then
      scope="extract"
    else
      echo "Usage: make.sh check [--for extract]" >&2
      return 1
    fi
  fi
  bold "Checking dependencies for: $scope"

  # Python
  if command -v "$PY" &>/dev/null; then
    local python_version
    python_version="$("$PY" --version 2>&1 | awk '{print $2}')"
    if python_version_supported; then
      green "  ✓ python $python_version (>= 3.10)"
    else
      red "  ✗ python $python_version is unsupported — Python >= 3.10 is required"
      print_python_guidance
      ok=false
    fi
  else
    red   "  ✗ python not found"
    print_python_guidance
    ok=false
  fi

  # Extraction has its own narrow dependency gate. Do not let unrelated
  # creation/cover packages block a read-only PDF extraction task.
  if [[ "$scope" == "extract" ]]; then
    if ! python_version_supported; then
      print_dependency_recovery_contract
      return 2
    fi
    if python_module_available pymupdf && python_module_available pdfplumber; then
      green "  ✓ structured extraction packages (pymupdf, pdfplumber)"
      green "\nExtraction dependencies satisfied."
      return 0
    fi
    yellow "  ⚠ structured extraction packages missing: pymupdf and/or pdfplumber"
    print_approved_rerun
    print_dependency_recovery_contract
    return 2
  fi

  # Base creation packages. Detection is read-only until the user grants installation.
  if ! python_version_supported; then
    yellow "  ⚠ python PDF packages not checked until Python >= 3.10 is selected"
    ok=false
  elif python_packages_available; then
    green "  ✓ python PDF packages"
  else
    # Resolve through the same helper as installation, before any protected write.
    if ! PYTHONPATH="$SCRIPTS${PYTHONPATH:+:$PYTHONPATH}" "$PY" -c "from runtime_deps import print_install_permissions; print_install_permissions()"; then
      red "  ✗ cannot resolve the Python dependency installation target"
      python_setup_failed=true
      ok=false
    elif install_allowed; then
      if PYTHONPATH="$SCRIPTS${PYTHONPATH:+:$PYTHONPATH}" "$PY" -c "from runtime_deps import ensure_packages; ensure_packages(['reportlab', 'pypdf', 'pdfplumber'])"; then
        green "  ✓ python PDF packages (installed after approval)"
      else
        red "  ✗ approved Python dependency installation failed — see the error above"
        python_setup_failed=true
        ok=false
      fi
    else
      yellow "  ⚠ python PDF packages missing — approval required before pip install"
      print_approved_rerun
      ok=false
    fi
  fi

  # Node.js
  if command -v "$NODE" &>/dev/null; then
    green "  ✓ JavaScript runtime $("$NODE" --version)"
  else
    yellow "  ⚠ node not found — optional cover rendering will be skipped"
    yellow "  Install Node.js 18+ only if the user requests a rendered cover."
    optional_missing=true
  fi

  green "  ✓ Playwright/Chromium are optional cover dependencies"

  # Poppler
  local pdftoppm_path pdfinfo_path
  if pdftoppm_path="$(poppler_bin pdftoppm)" && pdfinfo_path="$(poppler_bin pdfinfo)"; then
    green "  ✓ poppler ($pdftoppm_path, $pdfinfo_path)"
  else
    red "  ✗ poppler binaries not found"
    print_poppler_guidance
    print_macos_bootstrap_guidance
    ok=false
  fi

  if soffice_available; then
    green "  ✓ soffice ($SOFFICE; optional Word conversion)"
  else
    yellow "  ⚠ soffice missing — word2pdf will request installation or ARTIFACT_SOFFICE"
    optional_missing=true
  fi

  # matplotlib (optional — required for math/chart/flowchart; degrades gracefully)
  if python_version_supported && python_module_available matplotlib; then
    green "  ✓ matplotlib (math, chart, flowchart blocks enabled)"
  else
    yellow "  ⚠ matplotlib missing — request approval before enabling math/chart/flowchart blocks"
    optional_missing=true
  fi

  if $ok; then
    green "\nAll dependencies satisfied."
    if $optional_missing; then
      yellow "OPTIONAL_DEPENDENCY_ACTION_AVAILABLE=1"
      print_optional_dependency_guidance
    fi
    exit 0
  else
    if $python_setup_failed; then
      yellow "DEPENDENCY_ACTION_REQUIRED=1"
      yellow "PDF_PYTHON_SETUP_FAILED=1"
      yellow "  Resolve the Python error above; do not repeat an existing installation approval."
      yellow "  For a filesystem/network denial, request the exact PDF_INSTALL_PERMISSIONS."
      yellow "  Other missing dependencies above still require their own setup."
    else
      print_dependency_recovery_contract
    fi
    if $optional_missing; then
      print_optional_dependency_guidance
    fi
    yellow "\nSome dependencies are still unavailable after dynamic setup."
    exit 2
  fi
}

# ── fix ────────────────────────────────────────────────────────────────────────
cmd_fix() {
  cmd_check
}

# ── run ────────────────────────────────────────────────────────────────────────
cmd_run() {
  local title="Untitled Document"
  local type="general"
  local author=""
  local date=""
  local subtitle=""
  local abstract=""
  local cover_image=""
  local accent=""
  local cover_bg=""
  local content_file=""
  local out="output.pdf"
  local cover_requested=true
  local cover_rendered=false
  local workdir
  workdir="$(mktemp -d)"

  # Parse options
  while [[ $# -gt 0 ]]; do
    case "$1" in
      --title)        title="$2";        shift 2 ;;
      --type)         type="$2";         shift 2 ;;
      --author)       author="$2";       shift 2 ;;
      --date)         date="$2";         shift 2 ;;
      --subtitle)     subtitle="$2";     shift 2 ;;
      --abstract)     abstract="$2";     shift 2 ;;
      --cover-image)  cover_image="$2";  shift 2 ;;
      --accent)       accent="$2";       shift 2 ;;
      --cover-bg)     cover_bg="$2";     shift 2 ;;
      --content)      content_file="$2"; shift 2 ;;
      --out)          out="$2";          shift 2 ;;
      --no-cover)     cover_requested=false; shift ;;
      *) echo "Unknown option: $1"; exit 1 ;;
    esac
  done

  require_base_python_packages || return $?

  bold "Building: $title"
  echo "  Type    : $type"
  echo "  Output  : $out"

  # Step 1: tokens
  echo ""
  bold "Step 1/4  Generating design tokens..."
  local accent_args=()
  [[ -n "$accent"   ]] && accent_args+=(--accent   "$accent")
  [[ -n "$cover_bg" ]] && accent_args+=(--cover-bg "$cover_bg")
  "$PY" "$SCRIPTS/palette.py" \
    --title "$title" --type "$type" \
    --author "$author" --date "$date" \
    --out "$workdir/tokens.json" \
    "${accent_args[@]+"${accent_args[@]}"}"

  # Inject optional cover fields into tokens.json
  if [[ -n "$abstract" || -n "$cover_image" ]]; then
    PDF_ABSTRACT="$abstract" PDF_COVER_IMAGE="$cover_image" PDF_TOKENS="$workdir/tokens.json" \
    "$PY" - <<'PYEOF'
import json, os
with open(os.environ["PDF_TOKENS"]) as f:
    t = json.load(f)
abstract = os.environ.get("PDF_ABSTRACT", "")
cover_image = os.environ.get("PDF_COVER_IMAGE", "")
if abstract:
    t["abstract"] = abstract
if cover_image:
    t["cover_image"] = cover_image
with open(os.environ["PDF_TOKENS"], "w") as f:
    json.dump(t, f, indent=2)
PYEOF
  fi

  cat "$workdir/tokens.json" | "$PY" -c "
import json,sys
t=json.load(sys.stdin)
print(f'  Mood    : {t[\"mood\"]}')
print(f'  Pattern : {t[\"cover_pattern\"]}')
print(f'  Fonts   : {t[\"font_display\"]} / {t[\"font_body\"]}')"

  # Step 2: optional cover HTML + render. Chromium is a weak dependency:
  # dependency failures publish a body-only PDF; content/rendering failures
  # still fail so real document bugs are not hidden.
  if $cover_requested; then
    echo ""
    bold "Step 2/4  Rendering cover..."
    local subtitle_args=()
    [[ -n "$subtitle" ]] && subtitle_args=(--subtitle "$subtitle")
    "$PY" "$SCRIPTS/cover.py" \
      --tokens "$workdir/tokens.json" \
      --out "$workdir/cover.html" \
      "${subtitle_args[@]+"${subtitle_args[@]}"}"

    local cover_env=()
    if [[ -n "$NODE_BIN_DIR" ]]; then
      cover_env+=(
        "PATH=$NODE_BIN_DIR:$PATH"
        "ARTIFACT_NPM=${ARTIFACT_NPM:-$NODE_BIN_DIR/npm}"
      )
    fi
    if env "${cover_env[@]+"${cover_env[@]}"}" \
      "$NODE" "$SCRIPTS/render_cover.js" \
      --input "$workdir/cover.html" \
      --out   "$workdir/cover.pdf"; then
      cover_rendered=true
      green "  ✓ Cover rendered"
    else
      local cover_rc=$?
      case "$cover_rc" in
        2|127)
          cover_requested=false
          yellow "  ⚠ Cover renderer unavailable; continuing with body-only PDF."
          yellow "  ⚠ Cover QA is unverified. Install/enable Chromium and rerun for a cover."
          ;;
        *)
          echo "Cover rendering failed with exit code $cover_rc" >&2
          rm -rf "$workdir" 2>/dev/null || true
          return "$cover_rc"
          ;;
      esac
    fi
  else
    yellow "  Cover disabled by --no-cover; building body-only PDF."
  fi

  # Step 3: body
  echo ""
  bold "Step 3/4  Rendering body pages..."
  if [[ -z "$content_file" ]]; then
    # Generate a minimal placeholder body
    cat > "$workdir/content.json" <<'JSON'
[
  {"type":"h1",   "text":"Document Body"},
  {"type":"body", "text":"Replace this with your content.json file using --content path/to/content.json"},
  {"type":"body", "text":"See the content.json schema in the skill README for the full list of supported block types: h1, h2, h3, body, bullet, callout, table, pagebreak, spacer."}
]
JSON
    content_file="$workdir/content.json"
    yellow "  No content file provided — using placeholder body."
  fi

  "$PY" "$SCRIPTS/render_body.py" \
    --tokens  "$workdir/tokens.json" \
    --content "$content_file" \
    --out     "$workdir/body.pdf"
  green "  ✓ Body rendered"

  # Step 4: merge
  echo ""
  bold "Step 4/4  Merging and QA..."
  if $cover_rendered; then
    "$PY" "$SCRIPTS/merge.py" \
      --cover "$workdir/cover.pdf" \
      --body  "$workdir/body.pdf" \
      --out   "$out" \
      --title "$title"
  else
    "$PY" "$SCRIPTS/merge.py" \
      --body-only \
      --body "$workdir/body.pdf" \
      --out "$out" \
      --title "$title"
  fi

  # Cleanup
  rm -rf "$workdir" 2>/dev/null || true
}

# ── fill ──────────────────────────────────────────────────────────────────────
cmd_fill() {
  local input="" out="" values="" data_file="" inspect_only=false

  while [[ $# -gt 0 ]]; do
    case "$1" in
      --input)   input="$2";     shift 2 ;;
      --out)     out="$2";       shift 2 ;;
      --values)  values="$2";    shift 2 ;;
      --data)    data_file="$2"; shift 2 ;;
      --inspect) inspect_only=true; shift ;;
      *) echo "Unknown option: $1"; exit 1 ;;
    esac
  done

  if [[ -z "$input" ]]; then
    echo "Usage: make.sh fill --input form.pdf [--out filled.pdf] [--values '{...}'] [--data values.json] [--inspect]"
    exit 1
  fi

  if ! python_version_supported; then
    print_python_guidance
    return 2
  fi

  if $inspect_only || [[ -z "$out" && -z "$values" && -z "$data_file" ]]; then
    bold "Inspecting form fields in: $input"
    "$PY" "$SCRIPTS/fill_inspect.py" --input "$input"
    return
  fi

  bold "Filling form: $input → $out"

  if [[ -z "$out" || ( -n "$values" && -n "$data_file" ) || ( -z "$values" && -z "$data_file" ) ]]; then
    echo "Fill requires --out and exactly one of --values or --data." >&2
    return 1
  fi
  local val_args=()
  if [[ -n "$values" ]];    then val_args=(--values "$values"); fi
  if [[ -n "$data_file" ]]; then val_args=(--data "$data_file"); fi

  "$PY" "$SCRIPTS/fill_write.py" --input "$input" --out "$out" "${val_args[@]}"
}

# ── extract ───────────────────────────────────────────────────────────────────
cmd_extract() {
  local input="" out_dir="" render=false ocr=false dpi=144
  local extra_args=()

  while [[ $# -gt 0 ]]; do
    case "$1" in
      --input)   input="$2";   shift 2 ;;
      --out-dir) out_dir="$2"; shift 2 ;;
      --render)  render=true;  shift ;;
      --ocr)     ocr=true;     shift ;;
      --dpi)     dpi="$2";     shift 2 ;;
      --page-start|--page-end|--ocr-lang|--ocr-timeout)
        extra_args+=("$1" "$2"); shift 2 ;;
      *) echo "Unknown option: $1"; exit 1 ;;
    esac
  done

  if [[ -z "$input" || -z "$out_dir" ]]; then
    echo "Usage: make.sh extract --input source.pdf --out-dir extracted [--render] [--ocr] [--dpi 144]"
    exit 1
  fi

  local render_args=()
  $render && render_args+=(--render)
  $ocr && render_args+=(--ocr)
  if ! python_version_supported; then
    print_python_guidance
    print_dependency_recovery_contract
    return 2
  fi
  if ! python_module_available pymupdf || ! python_module_available pdfplumber; then
    if install_allowed && PYTHONPATH="$SCRIPTS${PYTHONPATH:+:$PYTHONPATH}" \
      "$PY" -c "from runtime_deps import ensure_packages; ensure_packages(['pymupdf', 'pdfplumber'])" \
      && python_module_available pymupdf && python_module_available pdfplumber; then
      green "  ✓ structured extraction packages installed after approval"
    else
      yellow "DEPENDENCY_ACTION_REQUIRED=1"
      yellow "INSTALL_APPROVAL_REQUIRED=1"
      yellow "  PDF structured extraction requires Python packages: pymupdf and pdfplumber."
      yellow "  Ask the user for approval before installing or downloading anything."
      print_approved_rerun
      print_dependency_recovery_contract
      exit 2
    fi
  fi
  if $ocr && ! command -v "${ARTIFACT_TESSERACT:-tesseract}" >/dev/null 2>&1; then
    yellow "DEPENDENCY_ACTION_REQUIRED=1"
    yellow "INSTALL_APPROVAL_REQUIRED=1"
    yellow "  OCR requested but the Tesseract executable is missing."
    yellow "  macOS: brew install tesseract"
    yellow "  Windows/Git Bash: install Tesseract, then rerun this same extract command."
    yellow "  Managed runtime: set PATH so tesseract.exe is discoverable."
    yellow "  Then rerun this same extract command."
    print_dependency_recovery_contract
    exit 2
  fi
  if $ocr && (! python_module_available pytesseract || ! python_module_available PIL); then
    if install_allowed && PYTHONPATH="$SCRIPTS${PYTHONPATH:+:$PYTHONPATH}" \
      "$PY" -c "from runtime_deps import ensure_packages; ensure_packages(['pytesseract', 'pillow'])" \
      && python_module_available pytesseract && python_module_available PIL; then
      green "  ✓ OCR Python packages installed after approval"
    else
      yellow "DEPENDENCY_ACTION_REQUIRED=1"
      yellow "INSTALL_APPROVAL_REQUIRED=1"
      yellow "  OCR requested but Python packages pytesseract and/or pillow are missing."
      print_approved_rerun
      print_dependency_recovery_contract
      exit 2
    fi
  fi
  bold "Extracting PDF evidence: $input"
  "$PY" "$SCRIPTS/extract_pdf.py" \
    --input "$input" \
    --out-dir "$out_dir" \
    --dpi "$dpi" \
    "${render_args[@]+"${render_args[@]}"}" \
    "${extra_args[@]+"${extra_args[@]}"}"
}

# ── word2pdf ─────────────────────────────────────────────────────────────────
cmd_word2pdf() {
  local input="" out="" workdir profile pdf_name timeout_ms

  while [[ $# -gt 0 ]]; do
    case "$1" in
      --input) input="$2"; shift 2 ;;
      --out)   out="$2";   shift 2 ;;
      *) echo "Unknown option: $1"; exit 1 ;;
    esac
  done

  if [[ -z "$input" || -z "$out" ]]; then
    echo "Usage: make.sh word2pdf --input source.docx --out output.pdf"
    exit 1
  fi
  if [[ ! -f "$input" ]]; then
    echo "Input file not found: $input" >&2
    exit 1
  fi
  case "${input##*.}" in
    doc|DOC|docx|DOCX) ;;
    *) echo "Unsupported Word format: $input (supported: .doc and .docx)" >&2; exit 1 ;;
  esac
  if ! soffice_available; then
    print_word_guidance
    return 2
  fi
  if ! python_version_supported; then
    print_python_guidance
    return 2
  fi
  timeout_ms="${ARTIFACT_TOOL_TIMEOUT_MS:-120000}"
  local pdfinfo_bin="" pdftoppm_bin="" qa_status="unverified"
  pdfinfo_bin="$(poppler_bin pdfinfo || true)"
  pdftoppm_bin="$(poppler_bin pdftoppm || true)"
  if [[ -z "$pdfinfo_bin" || -z "$pdftoppm_bin" ]]; then
    yellow "  ⚠ Poppler is unavailable; PDF will be retained with visual QA unverified."
  fi

  workdir="$(mktemp -d)"
  profile="$workdir/profile"
  mkdir -p "$profile" "$(dirname "$out")"
  pdf_name="$(basename "${input%.*}.pdf")"

  bold "Converting Word document: $input"
  if ! "$PY" "$SCRIPTS/soffice_convert.py" \
      --soffice "$SOFFICE" \
      --input "$input" \
      --outdir "$workdir" \
      --profile "$profile" \
      --timeout-ms "$timeout_ms" \
      >"$workdir/soffice.stdout" 2>"$workdir/soffice.stderr"; then
    cat "$workdir/soffice.stderr" >&2
    rm -rf "$workdir" 2>/dev/null || true
    return 3
  fi
  if [[ ! -f "$workdir/$pdf_name" ]]; then
    cat "$workdir/soffice.stdout" >&2
    cat "$workdir/soffice.stderr" >&2
    rm -rf "$workdir" 2>/dev/null || true
    echo "LibreOffice did not produce the expected PDF: $workdir/$pdf_name" >&2
    return 3
  fi

  mv "$workdir/$pdf_name" "$out"
  local pages="" size_kb validation_rc validation_file
  size_kb=$(( $(wc -c < "$out") / 1024 ))
  validation_file="$workdir/validation.json"
  if "$PY" "$SCRIPTS/validate_pdf.py" \
      --input "$out" \
      --source "$input" \
      >"$validation_file"; then
    cat "$validation_file"
  else
    validation_rc=$?
    cat "$validation_file"
    if [[ "$validation_rc" -eq 3 ]]; then
      yellow "  ⚠ PDF hard validation failed; output retained for diagnosis: $out"
      rm -rf "$workdir" 2>/dev/null || true
      return 3
    fi
    yellow "  ⚠ PDF validator unavailable; output retained: $out"
  fi

  if [[ -n "$pdfinfo_bin" ]]; then
    pages="$("$pdfinfo_bin" "$out" 2>/dev/null | awk '/^Pages:/ {print $2}' || true)"
  fi
  if [[ -z "$pages" ]]; then
    pages="$("$PY" -c 'import json,sys; print(json.load(open(sys.argv[1]))["pdf"].get("pages") or "")' "$validation_file" 2>/dev/null || true)"
  fi
  if [[ -n "$pdftoppm_bin" && "$pages" =~ ^[1-9][0-9]*$ ]]; then
    local qa_dir="$workdir/qa"
    mkdir -p "$qa_dir"
    if "$pdftoppm_bin" -png -r 96 "$out" "$qa_dir/page" >/dev/null 2>&1 &&
       [[ "$(find "$qa_dir" -type f -name 'page-*.png' | wc -l | tr -d ' ')" -ge "$pages" ]]; then
      qa_status="passed"
    else
      yellow "  ⚠ PDF visual QA failed; output retained: $out"
    fi
  else
    yellow "  ⚠ PDF page rendering skipped; output retained with QA unverified."
  fi

  green "  ✓ Word converted"
  echo "  Output  : $out"
  echo "  Pages   : ${pages:-unknown}"
  echo "  Size    : ${size_kb} KB"
  echo "  Render  : $qa_status"
  echo "  Visual QA: unverified (rendered images still require inspection)"
  rm -rf "$workdir" 2>/dev/null || true
}

# ── reformat ───────────────────────────────────────────────────────────────────
cmd_reformat() {
  local input="" title="Reformatted Document" type="general"
  local author="" date="" out="output.pdf" subtitle=""
  local tmpdir
  tmpdir="$(mktemp -d)"

  while [[ $# -gt 0 ]]; do
    case "$1" in
      --input)    input="$2";    shift 2 ;;
      --title)    title="$2";    shift 2 ;;
      --type)     type="$2";     shift 2 ;;
      --author)   author="$2";   shift 2 ;;
      --date)     date="$2";     shift 2 ;;
      --subtitle) subtitle="$2"; shift 2 ;;
      --out)      out="$2";      shift 2 ;;
      *) echo "Unknown option: $1"; exit 1 ;;
    esac
  done

  if [[ -z "$input" ]]; then
    echo "Usage: make.sh reformat --input source.md --title T --type TYPE --out output.pdf"
    exit 1
  fi

  require_base_python_packages || return $?

  bold "Parsing: $input"
  "$PY" "$SCRIPTS/reformat_parse.py" \
    --input "$input" \
    --out "$tmpdir/content.json" \
    --asset-dir "$tmpdir/extracted"
  green "  ✓ Parsed to content.json"

  bold "Applying design and building PDF..."
  local sub_args=()
  [[ -n "$subtitle" ]] && sub_args=(--subtitle "$subtitle")

  cmd_run \
    --title "$title" --type "$type" \
    --author "$author" --date "$date" \
    --content "$tmpdir/content.json" \
    --out "$out" \
    "${sub_args[@]+"${sub_args[@]}"}"

  rm -rf "$tmpdir" 2>/dev/null || true
}

# ── demo ──────────────────────────────────────────────────────────────────────
cmd_demo() {
  local tmpdir
  tmpdir="$(mktemp -d)"

  cat > "$tmpdir/content.json" <<'JSON'
[
  {"type":"h1",      "text":"Executive Summary"},
  {"type":"body",    "text":"This document was generated by pdf — a skill for creating visually polished PDFs. Every design decision is rooted in the document type and content, not a generic template."},
  {"type":"callout", "text":"Key insight: design tokens flow from palette.py through every renderer, keeping cover and body visually consistent."},

  {"type":"h1",      "text":"How It Works"},
  {"type":"h2",      "text":"The Token Pipeline"},
  {"type":"body",    "text":"The palette.py script infers a color palette and typography pair from the document type. These tokens are written to tokens.json and consumed by every downstream script."},
  {"type":"numbered","text":"palette.py generates color tokens, font selection, and the cover pattern"},
  {"type":"numbered","text":"cover.py renders the cover HTML using the selected pattern"},
  {"type":"numbered","text":"render_cover.js uses Playwright to convert the HTML cover to PDF"},
  {"type":"numbered","text":"render_body.py builds inner pages from content.json using ReportLab"},
  {"type":"numbered","text":"merge.py combines cover + body and runs final QA checks"},

  {"type":"h2",      "text":"Cover Patterns"},
  {"type":"table",
    "headers": ["Pattern",      "Document type",    "Visual character"],
    "rows": [
      ["fullbleed",   "report, general",   "Deep background · dot-grid texture"],
      ["split",       "proposal",          "Left dark panel · right dot-grid"],
      ["typographic", "resume, academic",  "Oversized display type · first-word accent"],
      ["atmospheric", "portfolio",         "Dark bg · radial glow · dot-grid"],
      ["magazine",    "magazine",          "Cream bg · centered · hero image"],
      ["darkroom",    "darkroom",          "Navy bg · centered · grayscale image"],
      ["terminal",    "terminal",          "Near-black · grid lines · monospace"],
      ["poster",      "poster",            "White · thick sidebar · oversized title"]
    ]
  },

  {"type":"h1",      "text":"Data Visualisation"},
  {"type":"h2",      "text":"Performance Metrics (Chart)"},
  {"type":"body",    "text":"Charts are rendered natively using matplotlib with a color palette derived from the document accent. No external chart services or image files required."},
  {"type":"chart",
    "chart_type": "bar",
    "title":      "Quarterly Performance",
    "labels":     ["Q1", "Q2", "Q3", "Q4"],
    "datasets": [
      {"label": "Revenue",  "values": [120, 145, 132, 178]},
      {"label": "Expenses", "values": [95,  108, 99,  122]}
    ],
    "y_label": "USD (thousands)",
    "caption": "Quarterly revenue vs. expenses"
  },

  {"type":"h2",      "text":"Market Share (Pie Chart)"},
  {"type":"chart",
    "chart_type": "pie",
    "labels":     ["Product A", "Product B", "Product C", "Other"],
    "datasets":   [{"values": [42, 28, 18, 12]}],
    "caption":    "Annual market share by product line"
  },

  {"type":"pagebreak"},

  {"type":"h1",      "text":"Mathematics"},
  {"type":"body",    "text":"Display math is rendered via matplotlib mathtext — no LaTeX binary installation required. Inline references use standard [N] notation in body text."},
  {"type":"math",    "text":"E = mc^2",                              "label":"(1)"},
  {"type":"math",    "text":"\\int_0^\\infty e^{-x^2}\\,dx = \\frac{\\sqrt{\\pi}}{2}", "label":"(2)"},
  {"type":"math",    "text":"\\sum_{n=1}^{\\infty} \\frac{1}{n^2} = \\frac{\\pi^2}{6}", "caption":"Basel problem (Euler, 1734)"},

  {"type":"h1",      "text":"Process Flow"},
  {"type":"body",    "text":"Flowcharts are drawn directly using matplotlib patches — no Graphviz or external tools needed. Supported node shapes: rect, diamond, oval, parallelogram."},
  {"type":"flowchart",
    "nodes": [
      {"id":"start",  "label":"Start",             "shape":"oval"},
      {"id":"input",  "label":"Receive Input",      "shape":"parallelogram"},
      {"id":"valid",  "label":"Valid?",             "shape":"diamond"},
      {"id":"proc",   "label":"Process Data",       "shape":"rect"},
      {"id":"err",    "label":"Return Error",        "shape":"rect"},
      {"id":"out",    "label":"Return Result",       "shape":"parallelogram"},
      {"id":"end",    "label":"End",                "shape":"oval"}
    ],
    "edges": [
      {"from":"start", "to":"input"},
      {"from":"input", "to":"valid"},
      {"from":"valid", "to":"proc",  "label":"Yes"},
      {"from":"valid", "to":"err",   "label":"No"},
      {"from":"proc",  "to":"out"},
      {"from":"err",   "to":"end"},
      {"from":"out",   "to":"end"}
    ],
    "caption": "Data validation and processing flow"
  },

  {"type":"h1",      "text":"Code Example"},
  {"type":"code",    "language":"python",
    "text":"# Design token pipeline\ntokens = palette.build_tokens(\n    title=\"Annual Report\",\n    doc_type=\"report\",\n    author=\"J. Smith\",\n    date=\"March 2026\",\n)\nhtml = cover.render(tokens)\npdf  = render_cover(html)"},

  {"type":"h1",      "text":"Design Principles"},
  {"type":"body",    "text":"The aesthetic system is documented in design/design.md. The core rule: every design decision must be rooted in the document content and purpose. A color chosen because it fits the content will always outperform a color chosen because it seems safe."},
  {"type":"h2",      "text":"Restraint over decoration"},
  {"type":"body",    "text":"The page is done when there is nothing left to remove. Accent color appears on section rules only — not on headings, not on bullets. No card components, no drop shadows."},
  {"type":"callout", "text":"A PDF passes the quality bar when a designer would not be embarrassed to hand it to a client."},

  {"type":"pagebreak"},
  {"type":"bibliography",
    "title": "References",
    "items": [
      {"id":"1","text":"Bringhurst, R. (2004). The Elements of Typographic Style (3rd ed.). Hartley & Marks."},
      {"id":"2","text":"Cairo, A. (2016). The Truthful Art: Data, Charts, and Maps for Communication. New Riders."},
      {"id":"3","text":"Hochuli, J. & Kinross, R. (1996). Designing Books: Practice and Theory. Hyphen Press."}
    ]
  }
]
JSON

  cmd_run \
    --title   "pdf demo" \
    --type    "report" \
    --author  "pdf skill" \
    --date    "$(date '+%B %Y')" \
    --subtitle "A demonstration of the token-based design pipeline" \
    --content "$tmpdir/content.json" \
    --out     "demo.pdf"

  rm -rf "$tmpdir" 2>/dev/null || true
}

# ── dispatch ───────────────────────────────────────────────────────────────────
main() {
  if [[ $# -lt 1 ]]; then
    bold "pdf — make.sh"
    echo ""
    echo "Usage: bash make.sh <command> [options]"
    echo ""
    echo "Commands:"
    echo "  check [--for extract]             Verify all or extraction dependencies"
    echo "  fix                               Explain missing bundled deps"
    echo "  run    --title T --type TYPE      CREATE: full pipeline → PDF"
    echo "         [--author A] [--date D] [--subtitle S]"
    echo "         [--abstract A] [--cover-image URL]"
    echo "         [--accent #HEX] [--cover-bg #HEX]"
    echo "         [--content content.json] [--out output.pdf]"
    echo "         [--no-cover]                  Skip optional Chromium cover"
    echo "  fill   --input f.pdf              FILL: inspect or fill form fields"
    echo "  extract --input f.pdf --out-dir D EXTRACT: text/images/tables/coordinates"
    echo "  word2pdf --input f.docx --out f.pdf WORD: LibreOffice conversion + QA"
    echo "  reformat --input doc.md           REFORMAT: parse doc → apply design → PDF"
    echo "  demo                              Build a full-featured demo PDF"
    exit 0
  fi

  # 在 set -u 解引用 $2 前统一拦截缺少值的参数。
  local previous="" arg
  for arg in "$@"; do
    if [[ -n "$previous" ]]; then
      previous=""
      continue
    fi
    case "$arg" in
      --title|--type|--author|--date|--subtitle|--abstract|--cover-image|--accent|--cover-bg|--content|--out|--input|--values|--data|--out-dir|--dpi|--page-start|--page-end|--ocr-lang|--ocr-timeout)
        previous="$arg" ;;
    esac
  done
  if [[ -n "$previous" ]]; then
    echo "Missing value for $previous" >&2
    return 1
  fi
  # 子工具固定使用本 skill 的依赖 helper。
  export PYTHONPATH="$SCRIPTS${PYTHONPATH:+:$PYTHONPATH}"
  # Resolve Python/Node/Poppler (explicit ARTIFACT_* or host auto-discovery).
  resolve_runtime

  case "$1" in
    check)    shift; cmd_check "$@" ;;
    fix)      cmd_fix   ;;
    run)      shift; cmd_run      "$@" ;;
    fill)     shift; cmd_fill     "$@" ;;
    extract)  shift; cmd_extract  "$@" ;;
    word2pdf) shift; cmd_word2pdf "$@" ;;
    reformat) shift; cmd_reformat "$@" ;;
    demo)     cmd_demo  ;;
    *)        echo "Unknown command: $1"; exit 1 ;;
  esac
}

main "$@"
