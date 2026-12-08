"""twin for agent/transports/codex_app_server_session.py:_notification_belongs_to_turn."""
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
    PY_MODULE = "agent/transports/codex_app_server_session.py"
    PY_FN = "_notification_belongs_to_turn"
    C_FN = "_notification_belongs_to_turn"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._notification_belongs_to_turn
            match = {"params": {"threadId": "t1", "turnId": "turn-1"}}
            foreign = {"params": {"threadId": "t9", "turnId": "turn-1"}}
            a = f(match, thread_id="t1", turn_id="turn-1")
            b = f(foreign, thread_id="t1", turn_id="turn-1")
            c = f({}, thread_id="t1", turn_id="turn-1")
            d = f("not-a-dict", thread_id="t1", turn_id="turn-1")
            return "%s:%s:%s:%s" % (a, b, c, d)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
