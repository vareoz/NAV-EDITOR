#!/usr/bin/env bash
# Check the PPTX artifact runtime. Pass --install to install optional Python
# packages into the artifact Python cache.
set -euo pipefail

PY_BIN="${ARTIFACT_PYTHON:-python3}"
BIN_DIR="${ARTIFACT_BIN_DIR:-}"
STATUS="READY"
INSTALL=0

if [ "${1:-}" = "--install" ]; then
  INSTALL=1
fi

echo "=== pptx Artifact Runtime Check ==="

if command -v "$PY_BIN" >/dev/null 2>&1; then
  printf "[OK]      %-14s %s\n" "python" "$("$PY_BIN" --version 2>&1 | awk '{print $2}')"
else
  printf "[FAIL]    %-14s missing; configure ARTIFACT_PYTHON or python3\n" "python"
  STATUS="NOT READY"
fi

check_py_module() {
  local package="$1"
  local module="$2"
  local required="$3"
  local script_dir
  script_dir="$(dirname "$0")"
  local import_check="import sys; sys.path.insert(0, sys.argv[1]); from runtime_deps import add_runtime_dir; add_runtime_dir(); import ${module}"
  if "$PY_BIN" -B -c "$import_check" "$script_dir" >/dev/null 2>&1; then
    printf "[OK]      %-14s available\n" "$module"
    return
  fi

  # Preserve existing runtime lookup; reuse/install missing packages in the
  # caller's workspace unless an explicit dependency directory was provided.
  local deps_dir="${ARTIFACT_PYTHON_DEPS_DIR:-}"
  if [ -z "$deps_dir" ]; then
    deps_dir="$("$PY_BIN" -B -c 'from pathlib import Path; import sys; print(Path.cwd() / ".pptx-runtime" / "python" / f"py{sys.version_info.major}{sys.version_info.minor}")')"
    if ARTIFACT_PYTHON_DEPS_DIR="$deps_dir" "$PY_BIN" -B -c "$import_check" "$script_dir" >/dev/null 2>&1; then
      printf "[OK]      %-14s available\n" "$module"
      return
    fi
  fi

  if [ "$INSTALL" = "1" ] && [ -n "${ARTIFACT_PYTHON:-}" ]; then
    if ARTIFACT_PYTHON_DEPS_DIR="$deps_dir" PYTHONDONTWRITEBYTECODE=1 "$ARTIFACT_PYTHON" -B "$(dirname "$0")/runtime_deps.py" "$package" >/dev/null 2>&1 \
      && ARTIFACT_PYTHON_DEPS_DIR="$deps_dir" "$PY_BIN" -B -c "$import_check" "$script_dir" >/dev/null 2>&1; then
      printf "[OK]      %-14s installed into artifact runtime\n" "$module"
    elif [ "$required" = "required" ]; then
      printf "[FAIL]    %-14s install failed\n" "$module"
      STATUS="NOT READY"
    else
      printf "[WARN]    %-14s install failed; standard OOXML extraction remains available\n" "$module"
    fi
  elif [ "$required" = "required" ]; then
    printf "[FAIL]    %-14s missing\n" "$module"
    STATUS="NOT READY"
  else
    printf "[WARN]    %-14s missing; standard OOXML extraction remains available\n" "$module"
  fi
}

if command -v "$PY_BIN" >/dev/null 2>&1; then
  check_py_module "python-pptx" "pptx" "optional"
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
  printf "[WARN]    %-14s missing; render QA cannot run\n" "soffice"
fi

echo "Status: $STATUS"
[ "$STATUS" = "READY" ]
