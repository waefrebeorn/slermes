"""twin for agent/transports/codex_app_server_session.py:_classify_oauth_failure."""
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
    PY_FN = "_classify_oauth_failure"
    C_FN = "_classify_oauth_failure"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._classify_oauth_failure
            a = f("token has expired")
            b = f("", stderr="invalid_grant")
            c = f("", stderr="HTTP 401 Unauthorized")
            d = f("plain error")
            return "%s:%s:%s:%s" % (a is not None, b is not None, c is None, d is None)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
