"""twin for tools/bot_relay.py:relay_root."""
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
    PY_FN = "relay_root"
    C_FN = "relay_root"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            d = Path(tempfile.mkdtemp(prefix="ve-root-"))
            p = self._mod.relay_root(d / "x")
            return "%s:%s" % (p.name, p.parent.name)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
