"""twin for tools/bot_relay.py:acquire_turn_lock."""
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
    PY_FN = "acquire_turn_lock"
    C_FN = "acquire_turn_lock"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-turnlock-"))
            ctx = mod.acquire_turn_lock(d, "prof1", timeout_seconds=0.5)
            with ctx as p:
                inside = (p == mod.turn_lock_path(d, "prof1"))
            return "%s:%s" % (p.name, inside)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
