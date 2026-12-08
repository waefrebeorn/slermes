"""twin for agent/redact.py:redact_sensitive_text."""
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
    PY_FN = "redact_sensitive_text"
    C_FN = "redact_sensitive_text"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            out = self._mod.redact_sensitive_text("key ghp_1234567890abcdefghij and API_KEY=supersecretvalue123 end", force=True)
            return "%s:%s:%s" % ("ghp_1234567890abcdefghij" in out, "supersecretvalue123" in out, "API_KEY" in out)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
