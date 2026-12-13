#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")" && pwd)"
DIST_DIR="$ROOT_DIR/dist"
BUILD_DIR="$ROOT_DIR/build"
mkdir -p "$DIST_DIR" "$BUILD_DIR"

echo "[1/5] Running native Linux C++20 unit & render test suite..."
g++ -std=c++20 -O2 -Wall -Wextra -I"$ROOT_DIR/src" "$ROOT_DIR/tests/test_engine.cpp" -o "$BUILD_DIR/test_engine"
"$BUILD_DIR/test_engine"

echo "[2/5] Compiling Windows PE resource metadata..."
x86_64-w64-mingw32-windres "$ROOT_DIR/src/win32/resource.rc" -O coff -o "$BUILD_DIR/resource.res"

echo "[3/5] Cross-compiling NAV-Editor.exe (Windows 64-bit native GUI, static linked)..."
x86_64-w64-mingw32-g++-posix -std=c++20 -O2 -Wall -Wno-unused-parameter \
  -mwindows -static -static-libgcc -static-libstdc++ \
  -I"$ROOT_DIR/src" \
  "$ROOT_DIR/src/win32/main_win32.cpp" "$BUILD_DIR/resource.res" \
  -lgdi32 -luser32 -lcomdlg32 -lshell32 -lole32 \
  -o "$DIST_DIR/NAV-Editor.exe"

echo "[4/5] Cross-compiling NAV-Render.exe (Windows 64-bit CLI batch renderer)..."
x86_64-w64-mingw32-g++-posix -std=c++20 -O2 -Wall \
  -static -static-libgcc -static-libstdc++ \
  -I"$ROOT_DIR/src" \
  "$ROOT_DIR/src/cli/nav_cli.cpp" \
  -o "$DIST_DIR/NAV-Render.exe"

echo "[5/5] Building Windows NSIS Installer (NAV-Editor-Setup.exe)..."
(cd "$ROOT_DIR/installer" && makensis -V2 nav_editor.nsi)

echo "=== BUILD COMPLETE ==="
ls -lh "$DIST_DIR"
file "$DIST_DIR"/*.exe
