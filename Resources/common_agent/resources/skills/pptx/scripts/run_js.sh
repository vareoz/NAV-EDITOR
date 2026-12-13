#!/usr/bin/env bash
# Run a CommonJS PptxGenJS builder with the same runtime and module lookup as its preflight.
set -euo pipefail

CHECK_ONLY=false
if [[ "${1:-}" == "--check" ]]; then
  CHECK_ONLY=true
  shift
fi
if [[ $# -lt 1 ]]; then
  echo "Usage: bash run_js.sh [--check] builder.cjs [builder arguments...]" >&2
  exit 1
fi

WORKSPACE_ROOT="$(pwd -P)"
NODE_RUNTIME="$WORKSPACE_ROOT/.pptx-runtime/node"
JS_BIN="$(command -v "${ARTIFACT_NODE:-node}" || command -v node || command -v bun)" || {
  echo "No Node or Bun runtime available; configure ARTIFACT_NODE." >&2
  exit 2
}
IS_BUN="$("$JS_BIN" -p '!!process.versions.bun')"
JS=("$JS_BIN")
if [[ "$IS_BUN" == true ]]; then
  # Probing must not auto-install packages or write the host's transpiler cache.
  JS+=(--no-install)
  export BUN_RUNTIME_TRANSPILER_CACHE_PATH=0
  export BUN_INSTALL_CACHE_DIR="$("$JS_BIN" -p 'require("path").resolve(process.argv[1])' "$NODE_RUNTIME/bun-cache")"
fi
# Check the shell path before converting it for a native Windows runtime.
if [[ ! -f "$1" ]]; then
  echo "Builder does not exist: $1" >&2
  exit 1
fi
BUILDER="$("${JS[@]}" -p 'require("path").resolve(process.argv[1])' "$1")"
shift
printf 'PPTX_JS_RUNTIME=%s\n' "$JS_BIN"
printf 'PPTX_JS_VERSION=%s\n' "$("$JS_BIN" --version)"

# Anchor lookup at the builder, not the helper or an unrelated `-e` directory.
PROBE='const req = require("module").createRequire(process.argv[1]);
const entry = process.argv[2]
  ? require.resolve(require("path").resolve(process.argv[2]))
  : req.resolve("pptxgenjs");
require(entry);
console.log("PPTX_MODULE_READY=" + entry);'
ORIGINAL_NODE_PATH="${NODE_PATH:-}"
NODE_PATH_SEPARATOR="$("${JS[@]}" -p 'require("path").delimiter')"
MODULE=""
CANDIDATE=""
probe() {
  local output last_line
  if output="$("${JS[@]}" -e "$PROBE" "$BUILDER" "$CANDIDATE" 2>&1)"; then
    last_line="${output##*$'\n'}"
    if [[ "$last_line" == PPTX_MODULE_READY=/* || "$last_line" == PPTX_MODULE_READY=?:* ]]; then
      MODULE="${last_line#PPTX_MODULE_READY=}"
      return 0
    fi
  fi
  MODULE="${output:-Dependency probe ended before confirming that PptxGenJS loaded.}"
  return 1
}
READY=false
MODULE_ROOTS=()
if [[ -n "${ARTIFACT_NODE_MODULES:-}" ]]; then
  MODULE_ROOTS+=("$ARTIFACT_NODE_MODULES")
fi
# The empty entry preserves the builder's ordinary module lookup when no
# explicit module root succeeds.
MODULE_ROOTS+=("" "$HOME/.bun/node_modules" "$NODE_RUNTIME/node_modules")
for MODULE_ROOT in "${MODULE_ROOTS[@]}"; do
  if [[ -n "$MODULE_ROOT" ]]; then
    [[ -d "$MODULE_ROOT/pptxgenjs" ]] || continue
    export NODE_PATH="$MODULE_ROOT${ORIGINAL_NODE_PATH:+$NODE_PATH_SEPARATOR$ORIGINAL_NODE_PATH}"
    CANDIDATE="$MODULE_ROOT/pptxgenjs"
  else
    export NODE_PATH="$ORIGINAL_NODE_PATH"
    CANDIDATE=""
  fi
  if probe; then READY=true; break; fi
done

if ! $READY; then
  if $CHECK_ONLY; then
    printf '%s\n' "$MODULE" >&2
    echo "PPTX_DEPENDENCY_ACTION_REQUIRED=1" >&2
    exit 2
  fi
  mkdir -p "$NODE_RUNTIME"
  # A project manifest keeps Bun from selecting an ancestor package.json.
  if [[ ! -e "$NODE_RUNTIME/package.json" ]]; then
    printf '{"name":"pptx-task-runtime","private":true}\n' > "$NODE_RUNTIME/package.json"
  fi
  if [[ "$IS_BUN" == true ]]; then
    "$JS_BIN" add --cwd "$NODE_RUNTIME" pptxgenjs
  elif command -v npm >/dev/null 2>&1; then
    PATH="$(dirname "$JS_BIN"):$PATH" npm install --prefix "$NODE_RUNTIME" --cache "$NODE_RUNTIME/npm-cache" --no-audit --no-fund pptxgenjs
  elif command -v bun >/dev/null 2>&1; then
    BUN_RUNTIME_TRANSPILER_CACHE_PATH=0 \
      BUN_INSTALL_CACHE_DIR="$("$JS_BIN" -p 'require("path").resolve(process.argv[1])' "$NODE_RUNTIME/bun-cache")" \
      bun add --cwd "$NODE_RUNTIME" pptxgenjs
  else
    echo "No npm or Bun installer available for the isolated PPTX runtime." >&2
    exit 2
  fi
  export NODE_PATH="$NODE_RUNTIME/node_modules${ORIGINAL_NODE_PATH:+$NODE_PATH_SEPARATOR$ORIGINAL_NODE_PATH}"
  CANDIDATE="$NODE_RUNTIME/node_modules/pptxgenjs"
  if ! probe; then
    printf '%s\n' "$MODULE" >&2
    echo "Installed PptxGenJS cannot be loaded from this builder; generation was not started." >&2
    exit 2
  fi
fi

export PPTXGENJS_MODULE="$MODULE"
printf 'PPTXGENJS_MODULE=%s\n' "$PPTXGENJS_MODULE"
if ! $CHECK_ONLY; then
  exec "${JS[@]}" "$BUILDER" "$@"
fi
