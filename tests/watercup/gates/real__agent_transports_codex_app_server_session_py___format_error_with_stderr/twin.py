"""twin for agent/transports/codex_app_server_session.py:_format_error_with_stderr."""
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
    PY_FN = "_format_error_with_stderr"
    C_FN = "_format_error_with_stderr"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Session = vars(mod).get("CodexAppServerSession")
            obj = object.__new__(Session)
            class _Client:
                def __init__(self, tail):
                    self._tail = tail
                def stderr_tail(self, n):
                    return list(self._tail)
            obj._client = None
            a = obj._format_error_with_stderr("prefix", "boom")
            obj._client = _Client([])
            b = obj._format_error_with_stderr("prefix", "boom")
            obj._client = _Client(["line1", "line2"])
            c = obj._format_error_with_stderr("prefix", "boom")
            return "%s|%s|%s" % (a, b, c)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
