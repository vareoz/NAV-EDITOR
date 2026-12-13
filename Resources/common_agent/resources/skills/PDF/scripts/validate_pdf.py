#!/usr/bin/env python3
"""Validate a generated PDF without making optional readers a hard dependency."""

from __future__ import annotations

import argparse
import json
import sys
import zipfile
from pathlib import Path
from xml.etree import ElementTree

try:
    from runtime_deps import _add_runtime_dir, _runtime_dir
    _add_runtime_dir(_runtime_dir())
except Exception:
    # Hard checks below remain available when the optional artifact runtime is
    # unavailable; structure checks will be reported as unverified.
    pass


def _source_summary(source: str) -> dict:
    result = {"path": source, "title": "", "table_count": None, "image_count": None}
    path = Path(source)
    if path.suffix.lower() not in {".docx", ".dotx"}:
        return result
    try:
        with zipfile.ZipFile(path) as archive:
            names = archive.namelist()
            result["image_count"] = sum(
                1 for name in names
                if name.startswith("word/media/") and not name.endswith("/")
            )
            document = archive.read("word/document.xml")
            root = ElementTree.fromstring(document)
            result["table_count"] = len(root.findall(
                ".//{http://schemas.openxmlformats.org/wordprocessingml/2006/main}tbl"
            ))
            if "docProps/core.xml" in names:
                root = ElementTree.fromstring(archive.read("docProps/core.xml"))
                for child in root.iter():
                    if child.tag.endswith("}title") and child.text:
                        result["title"] = child.text.strip()
                        break
    except (OSError, KeyError, zipfile.BadZipFile, ElementTree.ParseError):
        result["warning"] = "Could not inspect DOCX source structure"
    if not result["title"]:
        result["title"] = path.stem
    return result


def validate(pdf_path: str, source: str = "", expected_title: str = "") -> dict:
    path = Path(pdf_path)
    hard = {
        "exists": path.is_file(),
        "size_positive": False,
        "header_pdf": False,
        "eof_marker": False,
    }
    result = {
        "status": "error",
        "path": str(path),
        "hard_checks": hard,
        "pdf": {"pages": None, "text": "", "image_count": None, "table_candidates": None},
        "source": _source_summary(source) if source else None,
        "comparisons": {},
        "warnings": [],
    }
    if not hard["exists"]:
        result["error"] = "PDF file does not exist"
        return result

    size = path.stat().st_size
    with path.open("rb") as stream:
        hard["size_positive"] = size > 0
        hard["header_pdf"] = stream.read(5) == b"%PDF-"
        stream.seek(max(0, size - 4096))
        hard["eof_marker"] = b"%%EOF" in stream.read()
    if not all(hard.values()):
        result["error"] = "PDF hard checks failed"
        return result

    reader_errors = []
    try:
        from pypdf import PdfReader
    except ImportError as exc:
        result["warnings"].append(f"pypdf unavailable: {exc}")
    else:
        try:
            reader = PdfReader(str(path))
            result["pdf"]["pages"] = len(reader.pages)
        except Exception as exc:
            reader_errors.append(f"pypdf could not read PDF: {exc}")
        else:
            try:
                result["pdf"]["text"] = "\n".join(page.extract_text() or "" for page in reader.pages)
                result["pdf"]["image_count"] = sum(len(page.images) for page in reader.pages)
            except Exception as exc:
                result["warnings"].append(f"PDF text/image inspection failed: {exc}")

    try:
        import pdfplumber
    except ImportError as exc:
        result["warnings"].append(f"pdfplumber unavailable: {exc}")
    else:
        try:
            with pdfplumber.open(str(path)) as pdf:
                if result["pdf"]["pages"] is None:
                    result["pdf"]["pages"] = len(pdf.pages)
                try:
                    if not result["pdf"]["text"]:
                        result["pdf"]["text"] = "\n".join(page.extract_text() or "" for page in pdf.pages)
                    result["pdf"]["table_candidates"] = sum(len(page.find_tables()) for page in pdf.pages)
                except Exception as exc:
                    result["warnings"].append(f"table/text inspection failed: {exc}")
        except Exception as exc:
            reader_errors.append(f"pdfplumber could not read PDF: {exc}")
    result["warnings"].extend(reader_errors)
    if result["pdf"]["pages"] is None and reader_errors:
        result["error"] = "Available PDF readers failed to read the document"
        return result

    title = expected_title or (result["source"] or {}).get("title", "")
    if title:
        result["comparisons"]["title_found"] = title in result["pdf"]["text"]
        if not result["comparisons"]["title_found"]:
            result["warnings"].append("Expected title was not found in extracted PDF text")

    source_info = result["source"] or {}
    if source_info.get("image_count") is not None:
        result["comparisons"]["source_image_count"] = source_info["image_count"]
        result["comparisons"]["pdf_image_count"] = result["pdf"]["image_count"]
    if source_info.get("table_count") is not None:
        result["comparisons"]["source_table_count"] = source_info["table_count"]
        result["comparisons"]["pdf_table_candidates"] = result["pdf"]["table_candidates"]

    if result["pdf"]["pages"] is not None and result["pdf"]["pages"] < 1:
        result["error"] = "PDF page count is invalid"
        return result
    result["status"] = "ok" if result["pdf"]["pages"] is not None else "unverified"
    return result


def main() -> None:
    parser = argparse.ArgumentParser(description="Validate PDF hard checks and optional structure")
    parser.add_argument("--input", required=True)
    parser.add_argument("--source", default="")
    parser.add_argument("--title", default="")
    args = parser.parse_args()
    result = validate(args.input, args.source, args.title)
    print(json.dumps(result, ensure_ascii=False, indent=2))
    raise SystemExit(0 if result["status"] in {"ok", "unverified"} else 3)


if __name__ == "__main__":
    main()
