"""twin for agent/curator_backup.py:_utc_id."""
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
    PY_FN = "_utc_id"
    C_FN = "_utc_id"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            from datetime import datetime as _dt, timezone as _tz
            # Strengthened: the generated twin passed one fixed
            # datetime for every input. Parse the fixture ISO
            # string instead (absent -> the original fixed dt).
            raw = fx.get("now")
            if isinstance(raw, str) and raw:
                now = _dt.fromisoformat(raw)
            else:
                now = _dt(2026, 5, 1, 13, 5, 42, tzinfo=_tz.utc)
            a = mod._utc_id(now)
            return a
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
