"""twin for tools/environments/vercel_sandbox.py:_is_transient_vercel_error."""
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
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/environments/vercel_sandbox.py"
    PY_FN = "_is_transient_vercel_error"
    C_FN = "_is_transient_vercel_error"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            class _E503(Exception):
                status_code = 503
            class RateLimitError(Exception):
                pass
            inner = ValueError("root")
            inner.status_code = 429
            outer = RuntimeError("wrap")
            outer.__cause__ = inner
            a = mod._is_transient_vercel_error(ValueError("plain"))
            b = mod._is_transient_vercel_error(_E503("busy"))
            c = mod._is_transient_vercel_error(outer)
            d = mod._is_transient_vercel_error(RateLimitError("slow"))
            return "%s:%s:%s:%s" % (a, b, c, d)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
