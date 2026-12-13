#!/usr/bin/env python3
"""Validate basic DOCX package integrity without external installs."""

from __future__ import annotations

import argparse
import json
import sys
import zipfile
import xml.etree.ElementTree as ET
from pathlib import Path

try:
    from runtime_deps import add_runtime_dir

    add_runtime_dir()
except Exception:
    pass


REQUIRED_PARTS = [
    "[Content_Types].xml",
    "_rels/.rels",
    "word/document.xml",
]


def parse_xml(zf: zipfile.ZipFile, name: str) -> str | None:
    try:
        ET.fromstring(zf.read(name))
        return None
    except Exception as exc:  # noqa: BLE001 - report validation detail
        return str(exc)


def validate(path: Path) -> dict:
    result = {
        "file": str(path),
        "ok": True,
        "errors": [],
        "warnings": [],
        "parts": {},
    }

    if not path.exists():
        result["ok"] = False
        result["errors"].append(f"file not found: {path}")
        return result

    if path.suffix.lower() != ".docx":
        result["ok"] = False
        result["errors"].append("expected .docx file")
        return result

    try:
        with zipfile.ZipFile(path) as zf:
            names = set(zf.namelist())
            for part in REQUIRED_PARTS:
                exists = part in names
                result["parts"][part] = exists
                if not exists:
                    result["ok"] = False
                    result["errors"].append(f"missing required part: {part}")

            for name in sorted(n for n in names if n.endswith(".xml") or n.endswith(".rels")):
                err = parse_xml(zf, name)
                if err:
                    result["ok"] = False
                    result["errors"].append(f"xml parse error in {name}: {err}")

            if "word/document.xml" in names:
                root = ET.fromstring(zf.read("word/document.xml"))
                ns = {"w": "http://schemas.openxmlformats.org/wordprocessingml/2006/main"}
                body = root.find("w:body", ns)
                if body is None:
                    result["ok"] = False
                    result["errors"].append("word/document.xml has no w:body")
                elif len(list(body)) == 0:
                    result["warnings"].append("document body is empty")

            if "word/_rels/document.xml.rels" not in names:
                result["warnings"].append("document relationships part is absent")
    except zipfile.BadZipFile:
        result["ok"] = False
        result["errors"].append("not a valid zip/docx package")

    return result


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("docx")
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args()

    result = validate(Path(args.docx))
    if args.json:
        print(json.dumps(result, ensure_ascii=False, indent=2))
    else:
        print(f"File: {result['file']}")
        print(f"Status: {'PASS' if result['ok'] else 'FAIL'}")
        for err in result["errors"]:
            print(f"ERROR: {err}")
        for warning in result["warnings"]:
            print(f"WARN: {warning}")
    return 0 if result["ok"] else 1


if __name__ == "__main__":
    sys.exit(main())
