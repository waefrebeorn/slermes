"""twin for agent/redact.py:format."""
import json
import logging
import os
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
    PY_MODULE = "agent/redact.py"
    PY_FN = "format"
    C_FN = "format"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            rec = logging.LogRecord("testlog", logging.INFO, "x.py", 1, "tok ghp_1234567890abcdef1234 end", (), None)
            cls = vars(self._mod).get("RedactingFormatter")
            fmt = cls(fmt="%(message)s")
            out = fmt.format(rec)
            return "%s:%s" % ("1234567890abcdef" in out, ("..." in out or "***" in out))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
