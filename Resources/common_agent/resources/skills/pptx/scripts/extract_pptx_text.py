#!/usr/bin/env python3
"""Extract text, notes, and media metadata from a PPTX without loading raw bytes."""

from __future__ import annotations

import json
import sys
import zipfile
from pathlib import Path
from xml.etree import ElementTree as ET


NS = {
    "a": "http://schemas.openxmlformats.org/drawingml/2006/main",
}


def text_from_xml(data: bytes) -> list[str]:
    try:
        root = ET.fromstring(data)
    except ET.ParseError:
        return []

    values: list[str] = []
    for node in root.findall(".//a:t", NS):
        if node.text:
            text = node.text.strip()
            if text:
                values.append(text)
    return values


def numbered_xml_parts(names: list[str], prefix: str, suffix: str) -> list[str]:
    def sort_key(name: str) -> tuple[int, str]:
        stem = name.removeprefix(prefix).removesuffix(suffix)
        try:
            return (int(stem), name)
        except ValueError:
            return (10**9, name)

    return sorted(
        [name for name in names if name.startswith(prefix) and name.endswith(suffix)],
        key=sort_key,
    )


def extract(path: Path) -> dict:
    if not path.exists():
        raise FileNotFoundError(str(path))
    if not path.is_file():
        raise ValueError(f"not a file: {path}")

    with zipfile.ZipFile(path) as pptx:
        names = pptx.namelist()
        slide_parts = numbered_xml_parts(names, "ppt/slides/slide", ".xml")
        notes_parts = numbered_xml_parts(names, "ppt/notesSlides/notesSlide", ".xml")
        media_files = sorted(name for name in names if name.startswith("ppt/media/"))

        slides = []
        for index, slide_name in enumerate(slide_parts, start=1):
            slide_text = text_from_xml(pptx.read(slide_name))
            notes_name = f"ppt/notesSlides/notesSlide{index}.xml"
            notes_text = text_from_xml(pptx.read(notes_name)) if notes_name in names else []
            slides.append(
                {
                    "slide_number": index,
                    "path": slide_name,
                    "text": slide_text,
                    "notes": notes_text,
                }
            )

    return {
        "file": str(path),
        "size_bytes": path.stat().st_size,
        "slide_count": len(slide_parts),
        "notes_count": len(notes_parts),
        "media_count": len(media_files),
        "media_files": media_files,
        "slides": slides,
    }


def main(argv: list[str]) -> int:
    if len(argv) != 2:
        print("usage: extract_pptx_text.py <file.pptx>", file=sys.stderr)
        return 2

    try:
        result = extract(Path(argv[1]).expanduser())
    except Exception as exc:
        print(json.dumps({"error": str(exc)}, ensure_ascii=False), file=sys.stderr)
        return 1

    print(json.dumps(result, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))
