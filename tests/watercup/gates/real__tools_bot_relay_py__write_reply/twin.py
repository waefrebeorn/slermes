"""twin for tools/bot_relay.py:write_reply."""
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
    PY_FN = "write_reply"
    C_FN = "write_reply"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-reply-"))
            p1 = mod.write_reply(d, "a" * 32, reply="hi there")
            data1 = json.loads(p1.read_text(encoding="utf-8"))
            p2 = mod.write_reply(d, "a" * 32, reply="second", error="boom error")
            data2 = json.loads(p2.read_text(encoding="utf-8"))
            err = "none"
            try:
                mod.write_reply(d, "not-hex", reply="x")
            except Exception as exc:
                err = type(exc).__name__
            return "%s:%s:%s" % (data1["reply"], data2["reply"], err)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
