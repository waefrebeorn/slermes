"""twin for tools/bot_relay.py:_ensure_dirs."""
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
    PY_FN = "_ensure_dirs"
    C_FN = "_ensure_dirs"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-ensure-"))
            base = mod._ensure_dirs(d)
            return "%s:%s:%s:%s" % (base.name, (base / "outbox").is_dir(), (base / "claimed").is_dir(), (base / "replies").is_dir())
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
