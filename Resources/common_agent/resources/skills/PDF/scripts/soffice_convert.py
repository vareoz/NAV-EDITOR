#!/usr/bin/env python3
"""Run LibreOffice conversion with a cross-platform timeout."""

from __future__ import annotations

import argparse
import json
import subprocess
import sys


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--soffice", required=True)
    parser.add_argument("--input", required=True)
    parser.add_argument("--outdir", required=True)
    parser.add_argument("--profile", required=True)
    parser.add_argument("--timeout-ms", type=int, default=120000)
    args = parser.parse_args()

    command = [
        args.soffice,
        "--headless",
        "--nologo",
        "--nodefault",
        "--nofirststartwizard",
        f"-env:UserInstallation=file://{args.profile}",
        "--convert-to",
        "pdf",
        "--outdir",
        args.outdir,
        args.input,
    ]
    try:
        completed = subprocess.run(
            command,
            capture_output=True,
            text=True,
            timeout=max(args.timeout_ms, 1) / 1000,
            check=False,
        )
    except subprocess.TimeoutExpired as exc:
        print(json.dumps({
            "status": "error",
            "code": "CONVERTER_TIMEOUT",
            "error": f"soffice exceeded {args.timeout_ms} ms",
            "stdout": exc.stdout or "",
            "stderr": exc.stderr or "",
        }, ensure_ascii=False), file=sys.stderr)
        raise SystemExit(2)
    except OSError as exc:
        print(json.dumps({
            "status": "error",
            "code": "CONVERTER_EXEC_ERROR",
            "error": str(exc),
        }, ensure_ascii=False), file=sys.stderr)
        raise SystemExit(3)

    if completed.stdout:
        print(completed.stdout, end="")
    if completed.stderr:
        print(completed.stderr, end="", file=sys.stderr)
    if completed.returncode != 0:
        raise SystemExit(3)


if __name__ == "__main__":
    main()
