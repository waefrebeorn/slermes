"""twin for agent/redact.py:_redact_strict_url_credentials."""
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
    PY_FN = "_redact_strict_url_credentials"
    C_FN = "_redact_strict_url_credentials"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            return self._mod._redact_strict_url_credentials("https://user:passw0rd@example.com/path?token=abc123&safe=keep")
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
