#!/usr/bin/env python3
"""Render DOCX to PDF and PNG pages through bundled LibreOffice and Poppler."""

from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

try:
    from runtime_deps import add_runtime_dir

    add_runtime_dir()
except Exception:
    pass


def runtime_bin_dirs() -> list[Path]:
    dirs: list[Path] = []
    for var in ("ARTIFACT_BIN_DIR",):
        value = os.environ.get(var)
        if value:
            dirs.append(Path(value))
    return dirs


def find_bin(name: str) -> str | None:
    for bin_dir in runtime_bin_dirs():
        candidate = bin_dir / name
        if candidate.exists() and os.access(candidate, os.X_OK):
            return str(candidate)
    return shutil.which(name)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("docx")
    parser.add_argument("--output_dir", required=True)
    parser.add_argument("--emit_pdf", action="store_true")
    args = parser.parse_args()

    docx = Path(args.docx).resolve()
    out_dir = Path(args.output_dir).resolve()
    out_dir.mkdir(parents=True, exist_ok=True)

    soffice = find_bin("soffice")
    pdftoppm = find_bin("pdftoppm")

    if not soffice:
        print("soffice not found; bundle it in ARTIFACT_BIN_DIR", file=sys.stderr)
        return 2
    if not pdftoppm:
        print("pdftoppm not found; bundle Poppler in ARTIFACT_BIN_DIR", file=sys.stderr)
        return 2

    with tempfile.TemporaryDirectory(prefix="docx_render_") as tmp:
        tmp_path = Path(tmp)
        profile_dir = tmp_path / "lo-profile"
        cmd = [
            soffice,
            "--headless",
            "--nologo",
            "--nofirststartwizard",
            f"-env:UserInstallation=file://{profile_dir}",
            "--convert-to",
            "pdf",
            "--outdir",
            str(tmp_path),
            str(docx),
        ]
        proc = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        if proc.returncode != 0:
            print(proc.stdout)
            print(proc.stderr, file=sys.stderr)
            return proc.returncode

        pdf = tmp_path / f"{docx.stem}.pdf"
        if not pdf.exists():
            print(f"LibreOffice did not create expected PDF: {pdf}", file=sys.stderr)
            return 3

        if args.emit_pdf:
            shutil.copy2(pdf, out_dir / pdf.name)

        prefix = out_dir / "page"
        proc = subprocess.run(
            [pdftoppm, "-png", str(pdf), str(prefix)],
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
        )
        if proc.returncode != 0:
            print(proc.stdout)
            print(proc.stderr, file=sys.stderr)
            return proc.returncode

    pages = sorted(out_dir.glob("page-*.png"))
    if not pages:
        print("render produced no PNG pages", file=sys.stderr)
        return 3
    print(f"Rendered {len(pages)} page(s) to {out_dir}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
