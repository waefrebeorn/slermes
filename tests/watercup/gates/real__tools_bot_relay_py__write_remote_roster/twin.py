"""twin for tools/bot_relay.py:write_remote_roster."""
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
    PY_FN = "write_remote_roster"
    C_FN = "write_remote_roster"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-roster-"))
            rows = [{"profile": "default", "connection_id": "conn-1", "title": "CoS Bot"}, {"profile": "agent2", "handle": "@Agent2", "connection_id": "conn-2"}, {"profile": "agent2", "handle": "dupe", "connection_id": "conn-2"}, {"profile": "bad prof!", "connection_id": "c1"}]
            n = mod.write_remote_roster(d, rows)
            back = mod.read_remote_roster(d)
            return "%d:%s:%d" % (n, ",".join(sorted(r["profile"] for r in back)), len(back))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
