"""twin for hermes_cli/uninstall.py:remove_portable_tooling_windows."""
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
    PY_FN = "remove_portable_tooling_windows"
    C_FN = "remove_portable_tooling_windows"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-portable-"))
            home = d / "home"
            for sub in ("git", "node", "gateway-service"):
                (home / sub).mkdir(parents=True)
                (home / sub / "f.txt").write_text("x", encoding="utf-8")
            (home / "keep.txt").write_text("x", encoding="utf-8")
            removed = mod.remove_portable_tooling_windows(home)
            return "%s:%s:%s" % (",".join(sorted(p.name for p in removed)), (home / "keep.txt").exists(), (home / "git").exists())
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
