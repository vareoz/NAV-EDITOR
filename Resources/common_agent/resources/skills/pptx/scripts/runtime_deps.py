#!/usr/bin/env python3
"""Runtime dependency helper for PPTX artifact skill scripts."""

from __future__ import annotations

import importlib.util
import os
import subprocess
import sys
import sysconfig
from pathlib import Path


_PACKAGE_TO_MODULE = {
    "lxml": "lxml",
    "pillow": "PIL",
    "python-pptx": "pptx",
}


def runtime_dir() -> Path:
    override = os.environ.get("ARTIFACT_PYTHON_DEPS_DIR")
    if override:
        return Path(override).expanduser().resolve()
    tag = f"py{sys.version_info.major}{sys.version_info.minor}"
    here = Path(__file__).resolve()
    for parent in here.parents:
        if parent.name == "capcut_agent":
            return parent / "resources" / "runtime" / "python" / tag
    skill_root = here.parents[2]
    return skill_root.parent / "capcut_agent" / "resources" / "runtime" / "python" / tag


def _site_dir(path: Path) -> Path:
    return path / sysconfig.get_path("purelib", vars={"base": str(path), "platbase": str(path)})


def add_runtime_dir(path: Path | None = None) -> None:
    target = path or runtime_dir()
    for candidate in (_site_dir(target), target):
        text = str(candidate)
        if candidate.exists() and text not in sys.path:
            sys.path.insert(0, text)


def module_name(package: str) -> str:
    return _PACKAGE_TO_MODULE.get(package, package.replace("-", "_"))


def missing_packages(packages: list[str]) -> list[str]:
    add_runtime_dir()
    return [pkg for pkg in packages if importlib.util.find_spec(module_name(pkg)) is None]


def ensure_packages(packages: list[str]) -> None:
    missing = missing_packages(packages)
    if not missing:
        return

    target = runtime_dir()
    target.mkdir(parents=True, exist_ok=True)

    cmd = [
        sys.executable,
        "-m",
        "pip",
        "install",
        "--disable-pip-version-check",
        "--no-warn-script-location",
        "--no-cache-dir",
        "--upgrade",
        "--target",
        str(target),
        *missing,
    ]
    try:
        subprocess.check_call(cmd)
    except subprocess.CalledProcessError as exc:
        raise RuntimeError(
            "failed to install Python package(s): "
            + ", ".join(missing)
            + f" into {target} (exit {exc.returncode})"
        ) from exc

    add_runtime_dir(target)
    still_missing = missing_packages(packages)
    if still_missing:
        raise RuntimeError("installed package(s) still cannot be imported: " + ", ".join(still_missing))


def main() -> int:
    packages = sys.argv[1:] or ["python-pptx"]
    ensure_packages(packages)
    print(f"PPTX runtime ready: {runtime_dir()}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
