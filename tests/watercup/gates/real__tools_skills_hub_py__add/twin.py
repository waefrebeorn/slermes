"""twin for tools/skills_hub.py:add."""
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
    PY_MODULE = "tools/skills_hub.py"
    PY_FN = "add"
    C_FN = "add"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-tapsa-"))
            Tm = vars(mod).get("TapsManager")
            tm = Tm(d / "taps.json")
            a = tm.add("o/r")
            b = tm.add("o/r")
            taps = tm.list_taps()
            return "%s:%s:%d:%s" % (a, b, len(taps), taps[0]["path"] if taps else "-")
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
