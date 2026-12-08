"""twin for tools/bot_relay.py:_sweep_stale."""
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
    PY_MODULE = "tools/bot_relay.py"
    PY_FN = "_sweep_stale"
    C_FN = "_sweep_stale"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-sweep-"))
            base = mod._ensure_dirs(d)
            old = base / "claimed" / "old.json"
            old.write_text("{}", encoding="utf-8")
            fresh = base / "replies" / "fresh.json"
            fresh.write_text("{}", encoding="utf-8")
            t = time.time() - 7 * 3600
            os.utime(old, (t, t))
            n = mod._sweep_stale(base)
            return "%d:%s:%s" % (n, old.exists(), fresh.exists())
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
