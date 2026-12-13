#!/usr/bin/env bash
# Check the bundled DOCX artifact runtime. Pass --install to install missing
# optional Python packages into the shared artifact runtime cache.
set -euo pipefail

PY_BIN="${ARTIFACT_PYTHON:-python3}"
BIN_DIR="${ARTIFACT_BIN_DIR:-}"
STATUS="READY"
INSTALL=0

if [ "${1:-}" = "--install" ]; then
  INSTALL=1
fi

echo "=== docx Artifact Runtime Check ==="

if command -v "$PY_BIN" >/dev/null 2>&1; then
  printf "[OK]      %-14s %s\n" "python" "$("$PY_BIN" --version 2>&1 | awk '{print $2}')"
else
  printf "[FAIL]    %-14s missing; bundle Python in artifact runtime\n" "python"
  STATUS="NOT READY"
fi

check_py_module() {
  local package="$1"
  local module="$1"
  local required="$2"
  if [ "$package" = "python-docx" ]; then
    module="docx"
  fi
  local script_dir
  script_dir="$(dirname "$0")"
  local import_check="import sys; sys.path.insert(0, sys.argv[1]); from runtime_deps import add_runtime_dir; add_runtime_dir(); import ${module}"
  if "$PY_BIN" -c "$import_check" "$script_dir" >/dev/null 2>&1; then
    printf "[OK]      %-14s available\n" "$module"
  elif [ "$INSTALL" = "1" ]; then
    if "$PY_BIN" "$(dirname "$0")/runtime_deps.py" "$package" >/dev/null 2>&1 \
      && "$PY_BIN" -c "$import_check" "$script_dir" >/dev/null 2>&1; then
      printf "[OK]      %-14s installed into shared runtime\n" "$module"
    elif [ "$required" = "required" ]; then
      printf "[FAIL]    %-14s install failed\n" "$module"
      STATUS="NOT READY"
    else
      printf "[WARN]    %-14s install failed; OOXML fallback remains available\n" "$module"
    fi
  elif [ "$required" = "required" ]; then
    printf "[FAIL]    %-14s missing from bundled Python\n" "$module"
    STATUS="NOT READY"
  else
    printf "[WARN]    %-14s missing; related features may use OOXML fallback\n" "$module"
  fi
}

if command -v "$PY_BIN" >/dev/null 2>&1; then
  check_py_module "lxml" "optional"
  check_py_module "python-docx" "optional"
fi

SOFFICE=""
if [ -n "$BIN_DIR" ] && [ -x "$BIN_DIR/soffice" ]; then
  SOFFICE="$BIN_DIR/soffice"
elif command -v soffice >/dev/null 2>&1; then
  SOFFICE="$(command -v soffice)"
fi

if [ -n "$SOFFICE" ]; then
  printf "[OK]      %-14s %s\n" "soffice" "$SOFFICE"
else
  printf "[FAIL]    %-14s missing; render QA cannot run\n" "soffice"
  STATUS="NOT READY"
fi

if command -v zip >/dev/null 2>&1 && command -v unzip >/dev/null 2>&1; then
  printf "[OK]      %-14s available\n" "zip/unzip"
else
  printf "[WARN]    %-14s missing; Python zipfile fallback will be used\n" "zip/unzip"
fi

echo "Status: $STATUS"
[ "$STATUS" = "READY" ]
