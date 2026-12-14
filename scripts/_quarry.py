#!/usr/bin/env python3
"""Shared quarry locator for repo scripts.

No box paths: $SLERMES_QUARRY, then legacy $HERMES_QUARRY, then the
sibling checkout of this repo (../hermes-agent). Python: $WATERCUP_PYTHON,
then the quarry venv, then the running interpreter.
"""
import os
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent


def quarry() -> Path:
    for env in ("SLERMES_QUARRY", "HERMES_QUARRY"):
        v = os.environ.get(env)
        if v:
            return Path(v)
    return REPO.parent / "hermes-agent"


def quarry_python() -> str:
    for env in ("WATERCUP_PYTHON", "SLERMES_PYTHON"):
        v = os.environ.get(env)
        if v:
            return v
    cand = quarry() / ".venv" / "Scripts" / "python.exe"
    if cand.exists():
        return str(cand)
    return sys.executable


def portable_git() -> str:
    v = os.environ.get("SLERMES_GIT")
    if v:
        return v
    lad = os.environ.get("LOCALAPPDATA")
    if lad:
        cand = Path(lad) / "hermes" / "tools" / "git-2.53.0-win32-x64" / "mingw64" / "bin" / "git.exe"
        if cand.exists():
            return str(cand)
    return "git"
