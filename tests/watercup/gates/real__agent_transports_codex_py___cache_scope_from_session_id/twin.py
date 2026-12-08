"""twin for agent/transports/codex.py:_cache_scope_from_session_id."""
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
    PY_MODULE = "agent/transports/codex.py"
    PY_FN = "_cache_scope_from_session_id"
    C_FN = "_cache_scope_from_session_id"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._cache_scope_from_session_id
            a = f("cron_myjob_20260101_120000")
            b = f("sess-123")
            c = f(None)
            return "%s|%s|%s" % (a, b, c)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
