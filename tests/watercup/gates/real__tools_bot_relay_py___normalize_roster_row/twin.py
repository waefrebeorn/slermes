"""twin for tools/bot_relay.py:_normalize_roster_row."""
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
    PY_FN = "_normalize_roster_row"
    C_FN = "_normalize_roster_row"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._normalize_roster_row
            a = f({"profile": "default", "connection_id": "conn-1", "title": "CoS Bot", "description": "  lots   of   space  ", "online": True})
            b = f({"profile": "bad prof!", "connection_id": "c1"})
            c = f("not-a-dict")
            return "%s:%s:%s:%s:%s" % (a["handle"], a["online"], a["description"], b is None, c is None)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
