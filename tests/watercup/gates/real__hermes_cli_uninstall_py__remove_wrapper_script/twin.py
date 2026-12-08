"""twin for hermes_cli/uninstall.py:remove_wrapper_script."""
import io
import json
import logging
import os
import queue
import re
import sqlite3
import sys
import tempfile
import threading
import time
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/uninstall.py"
    PY_FN = "remove_wrapper_script"
    C_FN = "remove_wrapper_script"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            RealPath = mod.Path
            d = Path(tempfile.mkdtemp(prefix="ve-wrap-"))
            fake_home = d / "home"
            bin_dir = fake_home / ".local" / "bin"
            bin_dir.mkdir(parents=True)
            (bin_dir / "hermes").write_text("hermes_cli wrapper", encoding="utf-8")
            (bin_dir / "hermes-acp").write_text("unrelated tool", encoding="utf-8")
            class _FakePath(RealPath):
                @classmethod
                def home(cls):
                    return fake_home
            try:
                mod.Path = _FakePath
                removed = mod.remove_wrapper_script()
                return "%d:%s:%s" % (len(removed), (bin_dir / "hermes").exists(), (bin_dir / "hermes-acp").exists())
            finally:
                mod.Path = RealPath
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
