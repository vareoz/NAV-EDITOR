#!/usr/bin/env python3
"""Extract a compact text preview from a DOCX package."""

from __future__ import annotations

import argparse
import sys
import zipfile
import xml.etree.ElementTree as ET
from pathlib import Path

try:
    from runtime_deps import add_runtime_dir

    add_runtime_dir()
except Exception:
    pass


NS = {"w": "http://schemas.openxmlformats.org/wordprocessingml/2006/main"}


def paragraph_text(p: ET.Element) -> str:
    parts = []
    for node in p.iter():
        tag = node.tag.rsplit("}", 1)[-1]
        if tag in {"t", "delText"} and node.text:
            parts.append(node.text)
        elif tag == "tab":
            parts.append("\t")
        elif tag == "br":
            parts.append("\n")
    return "".join(parts).strip()


def preview(path: Path, limit: int) -> list[str]:
    with zipfile.ZipFile(path) as zf:
        root = ET.fromstring(zf.read("word/document.xml"))
    lines = []
    for p in root.findall(".//w:p", NS):
        text = paragraph_text(p)
        if text:
            lines.append(text)
        if len(lines) >= limit:
            break
    return lines


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("docx")
    parser.add_argument("--limit", type=int, default=80)
    args = parser.parse_args()

    path = Path(args.docx)
    if not path.exists():
        print(f"file not found: {path}", file=sys.stderr)
        return 1
    for line in preview(path, args.limit):
        print(line)
    return 0


if __name__ == "__main__":
    sys.exit(main())
