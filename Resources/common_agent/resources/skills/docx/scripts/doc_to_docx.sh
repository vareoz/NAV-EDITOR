#!/usr/bin/env bash
set -euo pipefail

usage() {
  echo "Usage: $(basename "$0") <file.doc> [output_directory]"
  echo "Convert .doc to .docx using LibreOffice."
  exit 1
}

if [ $# -lt 1 ]; then
  usage
fi

INPUT="$1"
OUTDIR="${2:-.}"

if [ ! -f "$INPUT" ]; then
  echo "Error: File not found: $INPUT"
  exit 1
fi

SOFFICE=""
if [ -n "${ARTIFACT_BIN_DIR:-}" ] &&
   [ -f "$ARTIFACT_BIN_DIR/soffice" ] && [ -x "$ARTIFACT_BIN_DIR/soffice" ]; then
  SOFFICE="$ARTIFACT_BIN_DIR/soffice"
elif command -v soffice &>/dev/null; then
  SOFFICE="$(command -v soffice)"
else
  echo "Error: soffice (LibreOffice) is required for .doc conversion but not found."
  echo "Bundle soffice in ARTIFACT_BIN_DIR or expose it through the artifact runtime."
  exit 1
fi

BASENAME=$(basename "$INPUT" .doc)
mkdir -p "$OUTDIR"

echo "Converting: $INPUT -> $OUTDIR/$BASENAME.docx"
"$SOFFICE" --headless --convert-to docx --outdir "$OUTDIR" "$INPUT" >/dev/null 2>&1

OUTPUT="$OUTDIR/$BASENAME.docx"
if [ ! -f "$OUTPUT" ]; then
  echo "Error: Conversion failed. Output file not created: $OUTPUT"
  exit 1
fi

echo "Success: $OUTPUT"
