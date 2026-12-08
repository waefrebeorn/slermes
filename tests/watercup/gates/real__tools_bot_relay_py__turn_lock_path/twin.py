"""twin for tools/bot_relay.py:turn_lock_path."""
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
    PY_FN = "turn_lock_path"
    C_FN = "turn_lock_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-lockp-"))
            a = mod.turn_lock_path(d / "r", "my profile!")
            b = mod.turn_lock_path(d / "r", "")
            return "%s:%s:%s:%s" % (a.name, a.parent.name, b.name, b.parent.name)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
