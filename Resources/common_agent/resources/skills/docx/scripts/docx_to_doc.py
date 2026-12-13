#!/usr/bin/env python3
"""Export a real legacy Word DOC without installing conversion software."""

import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET
import zipfile

from docx_validate import validate


WORD_NS = "http://schemas.openxmlformats.org/wordprocessingml/2006/main"
OLE_MAGIC = bytes.fromhex("d0cf11e0a1b11ae1")


def find_backend():
    bundled = Path(os.environ.get("ARTIFACT_BIN_DIR", "")) / "soffice"
    if os.environ.get("ARTIFACT_BIN_DIR") and bundled.is_file() and os.access(bundled, os.X_OK):
        return "soffice", str(bundled.resolve())
    soffice = shutil.which("soffice")
    if soffice:
        return "soffice", soffice
    if sys.platform == "darwin":
        textutil = shutil.which("textutil")
        if textutil:
            return "textutil", textutil
    return None, None


def source_text(source, native):
    result = validate(source)
    if not result["ok"]:
        raise ValueError("invalid DOCX: " + "; ".join(result["errors"]))
    with zipfile.ZipFile(source) as package:
        body = ET.fromstring(package.read("word/document.xml")).find("{%s}body" % WORD_NS)
        if native:
            # Accept known paragraph/run content only: e.g. OMML equations and
            # altChunk content have no w:t and can disappear from text readback.
            allowed = {"body", "p", "r", "t", "br", "cr", "tab", "hyperlink",
                       "bookmarkStart", "bookmarkEnd", "proofErr", "lastRenderedPageBreak"}
            allowed = {"{%s}%s" % (WORD_NS, tag) for tag in allowed}
            properties = {"{%s}%s" % (WORD_NS, tag) for tag in ("pPr", "rPr", "sectPr")}
            pending = [body]
            unknown_content = False
            while pending:
                node = pending.pop()
                if node.tag in properties:
                    continue
                if node.tag not in allowed:
                    unknown_content = True
                    break
                pending.extend(node)
            unsupported = {"numPr", "headerReference", "footerReference",
                           "rPrChange", "pPrChange", "sectPrChange"}
            unsupported = {"{%s}%s" % (WORD_NS, tag) for tag in unsupported}
            if unknown_content or any(node.tag in unsupported for node in body.iter()) or any(
                       name.startswith(("word/media/", "word/embeddings/", "word/header",
                                        "word/footer", "word/comments", "word/footnotes",
                                        "word/endnotes")) for name in package.namelist()):
                raise ValueError("textutil fallback supports simple text documents only; "
                                 "this DOCX requires LibreOffice to preserve its content")
        text = "".join(node.text or "" for node in body.iter("{%s}t" % WORD_NS))
        if not text.strip():
            raise ValueError("DOCX has no body text to verify after conversion")
        return text


def run(command):
    process = subprocess.run(command, capture_output=True, text=True, timeout=60)
    if process.returncode:
        raise RuntimeError("conversion command failed (exit %s): %s" %
                           (process.returncode, (process.stderr or process.stdout).strip()[:2000]))
    return process.stdout


def export(source, output, backend, executable):
    expected_text = source_text(source, native=backend == "textutil")
    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix=".doc-export-", dir=output.parent) as work:
        work = Path(work)
        if backend == "textutil":
            converted = work / "output.doc"
            run([executable, "-convert", "doc", "-output", str(converted), str(source)])
        else:
            # A private profile avoids dispatching conversion to an open Office
            # process. Never accept a stale file left by an earlier invocation.
            profile = "-env:UserInstallation=" + (work / "profile").as_uri()
            run([executable, profile, "--headless", "--convert-to", "doc:MS Word 97",
                 "--outdir", str(work), str(source)])
            converted = work / (source.stem + ".doc")
        if not converted.is_file():
            raise RuntimeError("converter did not create a DOC file")
        with converted.open("rb") as document:
            if document.read(8) != OLE_MAGIC:
                raise ValueError("output is not a binary Word DOC (OLE signature missing)")
        if backend == "textutil":
            actual_text = run([executable, "-convert", "txt", "-encoding", "UTF-8",
                               "-stdout", str(converted)])
        else:
            run([executable, profile, "--headless", "--convert-to", "txt:Text (encoded):UTF8",
                 "--outdir", str(work), str(converted)])
            actual_text = converted.with_suffix(".txt").read_text(encoding="utf-8-sig")
        # Exporters may change paragraph/table whitespace, but not body content.
        if "".join(expected_text.split()) != "".join(actual_text.lstrip("\ufeff").split()):
            raise ValueError("DOC readback body text differs from the source DOCX")
        os.replace(converted, output)
    return {"ok": True, "backend": backend, "executable": executable,
            "output": str(output), "binary_doc_verified": True,
            "body_text_verified": True, "visual_qa": "not_run",
            "warnings": ["Legacy conversion may change layout; visual QA is separate."]}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", nargs="?")
    parser.add_argument("output", nargs="?")
    parser.add_argument("--check", action="store_true", help="probe conversion capability only")
    args = parser.parse_args()
    backend, executable = find_backend()
    if not backend:
        print(json.dumps({"ok": False, "error": "legacy_doc_converter_missing",
                          "message": "Expose soffice in ARTIFACT_BIN_DIR/PATH, or macOS textutil "
                                     "on PATH for simple text. No software was installed."}))
        return 2
    if args.check:
        print(json.dumps({"ok": True, "backend": backend, "executable": executable,
                          "scope": "simple_text" if backend == "textutil" else "document"}))
        return 0
    if not args.source or not args.output:
        parser.error("source.docx and output.doc are required unless --check is used")
    source, output = Path(args.source).resolve(), Path(args.output).resolve()
    try:
        if output.suffix.lower() != ".doc":
            raise ValueError("output must have the .doc extension")
        result = export(source, output, backend, executable)
    except (ValueError, OSError, RuntimeError, subprocess.TimeoutExpired, ET.ParseError) as exc:
        print(json.dumps({"ok": False, "backend": backend, "error": str(exc)}, ensure_ascii=False))
        return 3
    print(json.dumps(result, ensure_ascii=False))
    return 0


if __name__ == "__main__":
    sys.exit(main())
