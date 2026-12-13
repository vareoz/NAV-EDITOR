#!/usr/bin/env python3
"""Extract a PDF into a layout-aware, reviewable document JSON package.

The extractor keeps independent evidence layers:
  - PyMuPDF text blocks and drawing coordinates
  - embedded images written to an assets directory
  - pdfplumber table candidates and cell coordinates
  - optional bounded page PNGs for visual/OCR review

It does not claim that a PDF's visual layout is perfectly reconstructable.
Coordinates are in PDF points with origin at the top-left of each page.
"""

from __future__ import annotations

import argparse
from contextlib import ExitStack
import hashlib
import io
import json
import os
import sys
from pathlib import Path

from runtime_deps import ensure_packages

ensure_packages(["pymupdf", "pdfplumber"])

import pymupdf as fitz  # type: ignore
import pdfplumber  # type: ignore

MAX_VISION_WIDTH_PX = 4096
MAX_VISION_TILE_HEIGHT_PX = 4096


def _bbox(values) -> list[float]:
    return [round(float(v), 3) for v in values]


def _text_blocks(page) -> list[dict]:
    result = []
    # 图片已由 _images 独立提取，避免 text dict 再复制整张扫描图。
    for block in page.get_text("dict", flags=fitz.TEXTFLAGS_DICT & ~fitz.TEXT_PRESERVE_IMAGES).get("blocks", []):
        if block.get("type") != 0:
            continue
        lines = []
        spans = []
        for line in block.get("lines", []):
            line_text = "".join(span.get("text", "") for span in line.get("spans", []))
            if line_text:
                lines.append(line_text)
            for span in line.get("spans", []):
                if span.get("text"):
                    spans.append({
                        "text": span["text"],
                        "bbox": _bbox(span["bbox"]),
                        "font": span.get("font", ""),
                        "size": round(float(span.get("size", 0)), 3),
                        "flags": int(span.get("flags", 0)),
                    })
        text = "\n".join(lines).strip()
        if text:
            result.append({
                "type": "text",
                "text": text,
                "bbox": _bbox(block["bbox"]),
                "lines": spans,
            })
    return result


def _images(doc, page, page_number: int, assets_dir: Path) -> list[dict]:
    result = []
    for image_index, image in enumerate(page.get_images(full=True), start=1):
        xref = image[0]
        try:
            extracted = doc.extract_image(xref)
            raw = extracted["image"]
            ext = extracted.get("ext", "bin")
            digest = hashlib.sha256(raw).hexdigest()[:16]
            name = f"page-{page_number:04d}-image-{image_index:03d}-{digest}.{ext}"
            path = assets_dir / name
            if not path.exists():
                path.write_bytes(raw)
            rects = page.get_image_rects(xref)
            result.append({
                "type": "image",
                "path": str(Path("assets") / name),
                "bbox": _bbox(rects[0]) if rects else None,
                "all_bboxes": [_bbox(rect) for rect in rects],
                "width": int(extracted.get("width", 0)),
                "height": int(extracted.get("height", 0)),
                "format": ext,
                "sha256": hashlib.sha256(raw).hexdigest(),
            })
        except Exception as exc:
            result.append({
                "type": "image",
                "xref": xref,
                "error": str(exc),
            })
    return result


def _tables(page) -> list[dict]:
    tables = []
    for table_index, table in enumerate(page.find_tables(), start=1):
        rows = table.extract()
        if not rows:
            continue
        clean_rows = [[cell if cell is not None else "" for cell in row] for row in rows]
        cells = []
        for row_index, row in enumerate(getattr(table, "rows", []) or []):
            for column_index, cell in enumerate(getattr(row, "cells", []) or []):
                text = ""
                if row_index < len(clean_rows) and column_index < len(clean_rows[row_index]):
                    text = clean_rows[row_index][column_index]
                if cell:
                    cells.append({
                        "row": row_index,
                        "column": column_index,
                        "text": text,
                        "bbox": _bbox(cell),
                    })
        tables.append({
            "type": "table",
            "index": table_index,
            "bbox": _bbox(table.bbox),
            "rows": clean_rows,
            "cells": cells,
        })
    return tables


def _page_tiles(page, dpi: int):
    """Yield bounded page regions suitable for OCR or a vision model."""
    scale = dpi / 72.0
    if page.rect.width * scale > MAX_VISION_WIDTH_PX:
        scale = MAX_VISION_WIDTH_PX / page.rect.width
    # 为非整数像素边界的向外取整预留 2px，确保实际 PNG 不超过上限。
    tile_height_pt = (MAX_VISION_TILE_HEIGHT_PX - 2) / scale
    y0 = float(page.rect.y0)
    y1 = float(page.rect.y1)
    tile_index = 1
    while y0 < y1:
        tile_y1 = min(y0 + tile_height_pt, y1)
        clip = fitz.Rect(page.rect.x0, y0, page.rect.x1, tile_y1)
        yield tile_index, clip, scale
        y0 = tile_y1
        tile_index += 1


def _render_pages(doc, pages_dir: Path, page_start: int, page_end: int, dpi: int) -> list[dict]:
    pages_dir.mkdir(parents=True, exist_ok=True)
    result = []
    for page_number in range(page_start, page_end + 1):
        page = doc[page_number - 1]
        for tile_index, clip, scale in _page_tiles(page, dpi):
            pixmap = page.get_pixmap(matrix=fitz.Matrix(scale, scale), clip=clip, alpha=False)
            name = f"page-{page_number:04d}-part-{tile_index:03d}.png"
            path = pages_dir / name
            pixmap.save(str(path))
            result.append({
                "page": page_number,
                "part": tile_index,
                "path": str(Path("pages") / name),
                "width": pixmap.width,
                "height": pixmap.height,
                "dpi": round(scale * 72, 3),
                "clip_bbox": _bbox(clip),
            })
    return result


def _ocr_page(page, dpi: int, lang: str = "eng", timeout: float = 60) -> list[dict]:
    ensure_packages(["pytesseract", "pillow"])
    from PIL import Image
    import pytesseract
    from pytesseract import Output

    pytesseract.pytesseract.tesseract_cmd = os.environ.get("ARTIFACT_TESSERACT", "tesseract")
    blocks = []
    for _, clip, scale in _page_tiles(page, dpi):
        pixmap = page.get_pixmap(matrix=fitz.Matrix(scale, scale), clip=clip, alpha=False)
        with Image.open(io.BytesIO(pixmap.tobytes("png"))) as image:
            data = pytesseract.image_to_data(image, lang=lang, timeout=timeout, output_type=Output.DICT)
        for index, text in enumerate(data.get("text", [])):
            text = (text or "").strip()
            if not text:
                continue
            x = float(data["left"][index]) / scale + clip.x0
            y = float(data["top"][index]) / scale + clip.y0
            w = float(data["width"][index]) / scale
            h = float(data["height"][index]) / scale
            blocks.append({
                "type": "ocr_text",
                "text": text,
                "bbox": _bbox(fitz.Rect(x, y, x + w, y + h) * page.derotation_matrix),
                "confidence": data["conf"][index],
            })
    return blocks


def extract(pdf_path: str, out_dir: str, render: bool, dpi: int, ocr: bool,
            page_start: int = 1, page_end: int | None = None,
            ocr_lang: str = "eng", ocr_timeout: float = 60) -> dict:
    if not 72 <= dpi <= 220:
        raise ValueError("--dpi must be between 72 and 220")
    if not 0 < ocr_timeout <= 600:
        raise ValueError("--ocr-timeout must be between 0 and 600 seconds")
    source = Path(pdf_path).expanduser().resolve()
    root = Path(out_dir).expanduser().resolve()
    assets_dir = root / "assets"
    root.mkdir(parents=True, exist_ok=True)
    assets_dir.mkdir(parents=True, exist_ok=True)

    pages = []
    rendered = []
    with ExitStack() as stack:
        doc = stack.enter_context(fitz.open(str(source)))
        if doc.needs_pass:
            raise ValueError("Encrypted PDF requires an unlocked copy; password input is not supported.")
        page_end = len(doc) if page_end is None else page_end
        if not 1 <= page_start <= page_end <= len(doc):
            raise ValueError(f"Invalid page range {page_start}..{page_end}; PDF has {len(doc)} pages")
        page_count = len(doc)
        metadata = dict(doc.metadata)
        table_pdf = None
        table_error = ""
        try:
            # 整个任务只打开一次；表格识别失败不能阻断文本和视觉证据。
            table_pdf = stack.enter_context(pdfplumber.open(str(source)))
        except Exception as exc:
            table_error = str(exc)
        for index in range(page_start, page_end + 1):
            page = doc[index - 1]
            page_data = {
                "page": index,
                "width": round(float(page.rect.width), 3),
                "height": round(float(page.rect.height), 3),
                "rotation": int(page.rotation),
                "blocks": _text_blocks(page),
                "images": _images(doc, page, index, assets_dir),
            }
            if ocr and not page_data["blocks"]:
                try:
                    page_data["ocr_blocks"] = _ocr_page(page, dpi, ocr_lang, ocr_timeout)
                except Exception as exc:
                    page_data["ocr_blocks"] = []
                    page_data["ocr_warning"] = str(exc)
            try:
                if table_pdf is None:
                    raise RuntimeError(table_error)
                table_page = table_pdf.pages[index - 1]
                page_data["tables"] = _tables(table_page)
                table_page.close()
            except Exception as exc:
                page_data["tables"] = []
                page_data["table_warning"] = str(exc)
            # 按页判断，不能让前面的文字页掩盖后面的扫描页。
            page_data["visual_fallback_required"] = not bool(
                page_data["blocks"] or page_data.get("ocr_blocks")
            )
            pages.append(page_data)
            if render or page_data["visual_fallback_required"]:
                rendered.extend(_render_pages(doc, root / "pages", index, index, dpi))

    fallback_pages = [page["page"] for page in pages if page["visual_fallback_required"]]
    visual_fallback_required = bool(fallback_pages)

    result = {
        "status": "partial" if any(page.get("ocr_warning") for page in pages) else "ok",
        "source": str(source),
        "format": "pdf",
        "page_count": page_count,
        "extracted_page_count": len(pages),
        "page_range": [page_start, page_end],
        "metadata": metadata,
        "pages": pages,
        "rendered_pages": rendered,
        "visual_fallback_required": visual_fallback_required,
        "visual_fallback_pages": fallback_pages,
        "coordinate_system": "PDF points; text/images/OCR: unrotated PyMuPDF page coordinates",
        "render_coordinate_system": "clip_bbox and page width/height: rotated PyMuPDF page coordinates",
        "table_coordinate_system": "pdfplumber page coordinates (may differ for rotated/cropped pages)",
        "warnings": [
            "PDF structure is evidence-based and best-effort; review rendered_pages for visual fidelity.",
            "OCR runs only with --ocr; empty pages require visual review, which may confirm a blank page.",
        ],
    }
    if visual_fallback_required:
        result["warnings"].append(
            "Some pages have no extracted text. Rendered page parts were generated automatically "
            "for bounded vision/OCR follow-up."
        )
    (root / "document.json").write_text(
        json.dumps(result, ensure_ascii=False, indent=2),
        encoding="utf-8",
    )
    return result


def main() -> None:
    parser = argparse.ArgumentParser(description="Extract PDF text, images, tables, coordinates, and review pages")
    parser.add_argument("--input", required=True, help="Input PDF")
    parser.add_argument("--out-dir", required=True, help="Output package directory")
    parser.add_argument("--render", action="store_true", help="Also render pages to bounded PNGs")
    parser.add_argument("--ocr", action="store_true", help="Run OCR on pages, requires an installed Tesseract binary")
    parser.add_argument("--dpi", type=int, default=144, help="PNG DPI, bounded to 72..220")
    parser.add_argument("--page-start", type=int, default=1, help="First page, 1-based")
    parser.add_argument("--page-end", type=int, help="Last page, inclusive")
    parser.add_argument("--ocr-lang", default="eng", help="Installed Tesseract languages, e.g. chi_sim+eng")
    parser.add_argument("--ocr-timeout", type=float, default=60, help="Seconds per OCR tile (max 600)")
    args = parser.parse_args()

    if not os.path.isfile(args.input):
        print(json.dumps({"status": "error", "error": f"File not found: {args.input}"}), file=sys.stderr)
        raise SystemExit(1)
    if not args.input.lower().endswith(".pdf"):
        print(json.dumps({"status": "error", "error": "Only .pdf input is supported"}), file=sys.stderr)
        raise SystemExit(1)
    if not 72 <= args.dpi <= 220:
        print(json.dumps({"status": "error", "error": "--dpi must be between 72 and 220"}), file=sys.stderr)
        raise SystemExit(1)

    try:
        result = extract(args.input, args.out_dir, args.render, args.dpi, args.ocr,
                         args.page_start, args.page_end, args.ocr_lang, args.ocr_timeout)
    except Exception as exc:
        print(json.dumps({"status": "error", "error": str(exc)}), file=sys.stderr)
        raise SystemExit(3)

    print(json.dumps({
        "status": result["status"],
        "out_dir": str(Path(args.out_dir).expanduser().resolve()),
        "page_count": result["page_count"],
        "extracted_page_count": result["extracted_page_count"],
        "text_block_count": sum(len(page["blocks"]) for page in result["pages"]),
        "image_count": sum(len(page["images"]) for page in result["pages"]),
        "table_count": sum(len(page["tables"]) for page in result["pages"]),
        "rendered_page_count": len(result["rendered_pages"]),
        "ocr_block_count": sum(len(page.get("ocr_blocks", [])) for page in result["pages"]),
        "visual_fallback_required": result["visual_fallback_required"],
        "visual_fallback_pages": result["visual_fallback_pages"],
        "ocr_warnings": [{"page": page["page"], "error": page["ocr_warning"]}
                         for page in result["pages"] if page.get("ocr_warning")],
    }, ensure_ascii=False, indent=2))


if __name__ == "__main__":
    main()
