"""twin for agent/curator_backup.py:_unstage."""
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
    PY_MODULE = "agent/curator_backup.py"
    PY_FN = "_unstage"
    C_FN = "_unstage"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-unstage-"))
            orig1 = d / "orig1.txt"
            orig1.write_text("current", encoding="utf-8")
            staged1 = d / "staged1.txt"
            staged1.write_text("staged-content", encoding="utf-8")
            orig2 = d / "orig2.txt"
            orig2.write_text("cur2", encoding="utf-8")
            failed = mod._unstage([(orig1, staged1), (orig2, d / "nope.txt")])
            return "%s:%s" % (orig1.read_text(encoding="utf-8") if orig1.exists() else "-", failed)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
