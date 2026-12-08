"""twin for agent/redact.py:redact_cdp_url."""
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
    PY_FN = "redact_cdp_url"
    C_FN = "redact_cdp_url"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            return self._mod.redact_cdp_url("http://user:passw0rd@example.com:9222/path?token=abc123&safe=keep")
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
