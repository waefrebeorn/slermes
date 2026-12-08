"""twin for tools/bot_relay.py:read_remote_roster."""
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
    PY_FN = "read_remote_roster"
    C_FN = "read_remote_roster"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-readroster-"))
            base = mod.relay_root(d)
            missing = mod.read_remote_roster(d)
            base.mkdir(parents=True, exist_ok=True)
            (base / "roster.json").write_text(json.dumps({"agents": [{"profile": "default", "connection_id": "conn-1"}, {"profile": "bad!", "connection_id": "c1"}]}), encoding="utf-8")
            a = mod.read_remote_roster(d)
            (base / "roster.json").write_text("not json{", encoding="utf-8")
            bad = mod.read_remote_roster(d)
            return "%d:%s:%d:%d" % (len(missing), a[0]["handle"] if a else "-", len(a), len(bad))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
