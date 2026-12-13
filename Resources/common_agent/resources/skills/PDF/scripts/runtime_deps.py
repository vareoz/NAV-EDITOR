#!/usr/bin/env python3
"""Small runtime dependency helper for artifact skill scripts."""

from __future__ import annotations

import importlib.util
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path


_PACKAGE_TO_MODULE = {
    "pypdf": "pypdf",
    "reportlab": "reportlab",
    "pdfplumber": "pdfplumber",
    "pymupdf": "pymupdf",
    "pillow": "PIL",
    "matplotlib": "matplotlib",
}


def _user_cache_dir() -> Path:
    if os.name == "nt":
        base = os.environ.get("LOCALAPPDATA") or os.environ.get("USERPROFILE")
        if base:
            return Path(base) / "pdf-skill" / "runtime"
    base = os.environ.get("XDG_CACHE_HOME")
    if base:
        return Path(base) / "pdf-skill" / "runtime"
    return Path.home() / ".cache" / "pdf-skill" / "runtime"


def _runtime_dir() -> Path:
    override = os.environ.get("ARTIFACT_PYTHON_DEPS_DIR")
    if override:
        return Path(override).expanduser().resolve()
    tag = f"py{sys.version_info.major}{sys.version_info.minor}"
    # Explicit product runtime is preferred. Otherwise use the current user's
    # cache, never a path tied to a particular skill checkout or workspace.
    roots: list[Path] = []
    runtime_root = os.environ.get("ARTIFACT_RUNTIME_ROOT")
    if runtime_root:
        roots.append(Path(runtime_root).expanduser())
    roots.append(_user_cache_dir())
    for root in roots:
        target = root / "python" / tag
        try:
            # 检查阶段不创建目录；安装时才写入选定 runtime。
            ancestor = target
            while not ancestor.exists():
                ancestor = ancestor.parent
            if target.is_dir() or os.access(ancestor, os.W_OK):
                return target
        except OSError:
            continue
    raise RuntimeError(
        "cannot create a writable Python dependency directory; "
        "set ARTIFACT_PYTHON_DEPS_DIR or ARTIFACT_RUNTIME_ROOT to a writable path"
    )


def _add_runtime_dir(path: Path) -> None:
    # pip --target 的模块直接位于目标目录，不能经 sysconfig 引入宿主 site-packages。
    if path.is_dir():
        text = str(path)
        if text not in sys.path:
            sys.path.insert(0, text)


def _install_write_root(target: Path) -> Path:
    """Include missing parents that mkdir(parents=True) must create."""
    root = target.resolve()
    while not root.exists() and not root.parent.exists():
        root = root.parent
    return root


def print_install_permissions() -> None:
    """Report the install subtree without creating directories during preflight."""
    permissions = {
        "file_system": {"write": [str(_install_write_root(_runtime_dir()))]},
        "network": {"enabled": True},
    }
    print("PDF_INSTALL_PERMISSIONS=" + json.dumps(permissions, ensure_ascii=False), flush=True)


def _module_name(package: str) -> str:
    return _PACKAGE_TO_MODULE.get(package, package.replace("-", "_"))


def ensure_packages(packages: list[str]) -> None:
    runtime_path = None
    try:
        runtime_path = _runtime_dir()
        _add_runtime_dir(runtime_path)
    except (OSError, RuntimeError):
        # A read-only installed skill can still use system packages. If those
        # are absent, the later error explains how to choose a writable root.
        pass

    missing = [pkg for pkg in packages if importlib.util.find_spec(_module_name(pkg)) is None]
    if not missing:
        return

    if os.environ.get("ARTIFACT_ALLOW_INSTALL", "").lower() not in {"1", "true", "yes"}:
        print_install_permissions()
        print("DEPENDENCY_ACTION_REQUIRED=1\nUSER_DECISION_REQUIRED=1\n"
              "Dependency installation requires explicit user approval.\n"
              "After approval, rerun the invoking PDF skill command with "
              "ARTIFACT_ALLOW_INSTALL=1. The skill resolves its own runtime "
              "directory and interpreter.", file=sys.stderr)
        raise SystemExit(2)

    target = runtime_path or _runtime_dir()
    target.mkdir(parents=True, exist_ok=True)
    _add_runtime_dir(target)
    missing = [pkg for pkg in packages if importlib.util.find_spec(_module_name(pkg)) is None]
    if not missing:
        return

    cmd = [
        sys.executable,
        "-m",
        "pip",
        "install",
        "--disable-pip-version-check",
        "--no-warn-script-location",
        "--no-cache-dir",
        "--upgrade",
        "--no-user",
        "--prefix", "",
        "--root", Path(tempfile.gettempdir()).resolve().anchor,
        "--target",
        str(target),
        *missing,
    ]
    # Keep the package source, certificates and proxy settings. Override only
    # install destinations, which otherwise conflict with pip's --target staging.
    env = os.environ.copy()
    for key in ("PIP_TARGET", "PIP_PREFIX", "PIP_ROOT", "PIP_USER"):
        env.pop(key, None)
    try:
        subprocess.check_call(cmd, env=env)
    except subprocess.CalledProcessError as exc:
        raise RuntimeError(
            "failed to install Python package(s): "
            + ", ".join(missing)
            + f" into the selected runtime (exit {exc.returncode})"
        ) from exc

    _add_runtime_dir(target)
    still_missing = [pkg for pkg in packages if importlib.util.find_spec(_module_name(pkg)) is None]
    if still_missing:
        raise RuntimeError("installed package(s) still cannot be imported: " + ", ".join(still_missing))
