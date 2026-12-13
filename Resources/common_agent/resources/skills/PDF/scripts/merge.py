#!/usr/bin/env python3
"""
merge.py — Merge cover.pdf + body.pdf → final.pdf and print a QA report.

Usage:
    python3 merge.py --cover cover.pdf --body body.pdf --out final.pdf
    python3 merge.py --cover cover.pdf --body body.pdf --out final.pdf --title "My Report"

Exit codes: 0 success, 1 bad args/missing file, 2 missing dep, 3 merge error
"""

import argparse
import json
import os
import sys

from runtime_deps import ensure_packages

ensure_packages(["pypdf"])

from pypdf import PdfWriter, PdfReader


def merge(cover_path: str, body_path: str, out_path: str, title: str = "") -> dict:
    writer = PdfWriter()

    for fpath, label in [(cover_path, "cover"), (body_path, "body")]:
        if not os.path.exists(fpath):
            return {"status": "error", "error": f"{label} file not found: {fpath}"}
        reader = PdfReader(fpath)
        for page in reader.pages:
            writer.add_page(page)

    # Set PDF metadata
    if title:
        writer.add_metadata({"/Title": title})

    os.makedirs(os.path.dirname(os.path.abspath(out_path)), exist_ok=True)
    with open(out_path, "wb") as f:
        writer.write(f)

    size_kb = os.path.getsize(out_path) // 1024
    total_pages = len(writer.pages)

    # ── QA checks ─────────────────────────────────────────────────────────────
    warnings = []

    # Page count sanity
    cover_pages = len(PdfReader(cover_path).pages)
    body_pages  = len(PdfReader(body_path).pages)
    if cover_pages != 1:
        warnings.append(f"Cover PDF has {cover_pages} pages (expected 1)")

    # File size sanity
    if size_kb < 20:
        warnings.append(f"Output is very small ({size_kb} KB) — may have blank pages")
    if size_kb > 50_000:
        warnings.append(f"Output is very large ({size_kb} KB) — consider compressing images")

    report = {
        "status":       "ok",
        "out":          out_path,
        "total_pages":  total_pages,
        "cover_pages":  cover_pages,
        "body_pages":   body_pages,
        "size_kb":      size_kb,
        "visual_qa":    "unverified",
    }
    if warnings:
        report["warnings"] = warnings

    return report


def merge_body_only(body_path: str, out_path: str, title: str = "") -> dict:
    """Publish the body PDF when the optional cover renderer is unavailable."""
    if not os.path.exists(body_path):
        return {"status": "error", "error": f"body file not found: {body_path}"}

    reader = PdfReader(body_path)
    writer = PdfWriter()
    for page in reader.pages:
        writer.add_page(page)
    if title:
        writer.add_metadata({"/Title": title})

    os.makedirs(os.path.dirname(os.path.abspath(out_path)), exist_ok=True)
    with open(out_path, "wb") as f:
        writer.write(f)

    size_kb = os.path.getsize(out_path) // 1024
    return {
        "status": "ok",
        "out": out_path,
        "total_pages": len(writer.pages),
        "cover_pages": 0,
        "body_pages": len(writer.pages),
        "size_kb": size_kb,
        "cover_status": "omitted",
        "visual_qa": "unverified",
        "warnings": ["Cover omitted because the optional Chromium renderer was unavailable"],
    }


def main():
    parser = argparse.ArgumentParser(description="Merge cover + body PDFs")
    parser.add_argument("--cover")
    parser.add_argument("--body",  required=True)
    parser.add_argument("--body-only", action="store_true")
    parser.add_argument("--out",   required=True)
    parser.add_argument("--title", default="")
    args = parser.parse_args()

    if args.body_only:
        result = merge_body_only(args.body, args.out, args.title)
    elif not args.cover:
        parser.error("--cover is required unless --body-only is set")
    else:
        result = merge(args.cover, args.body, args.out, args.title)

    if result["status"] == "error":
        print(json.dumps(result), file=sys.stderr)
        sys.exit(3)

    print(json.dumps(result))

    # Human-readable QA summary
    print(f"\n── Build complete ──────────────────────────────────────")
    print(f"  Output  : {result['out']}")
    if result.get("cover_status") == "omitted":
        print(f"  Pages   : {result['total_pages']} body pages (cover omitted)")
    else:
        print(f"  Pages   : {result['total_pages']} total (1 cover + {result['body_pages']} body)")
    print(f"  Size    : {result['size_kb']} KB")
    if result.get("warnings"):
        print(f"  ⚠  Warnings:")
        for w in result["warnings"]:
            print(f"     • {w}")
    else:
        print(f"  ✓  No page-count/file-size warnings")
    print("  Visual QA: unverified (render and inspect final pages)")
    print(f"────────────────────────────────────────────────────────\n")


if __name__ == "__main__":
    main()
