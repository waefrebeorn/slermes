"""twin for agent/transports/codex_app_server_session.py:_notification_scope_ids."""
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
    PY_FN = "_notification_scope_ids"
    C_FN = "_notification_scope_ids"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._notification_scope_ids
            a = f({"params": {"threadId": "t1", "turnId": "turn-1"}})
            b = f({"params": {"turn": {"id": "turn-2", "threadId": "t2"}}})
            c = f({"params": "nope"})
            return "%s:%s|%s:%s|%s:%s" % (a[0], a[1], b[0], b[1], c[0], c[1])
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
