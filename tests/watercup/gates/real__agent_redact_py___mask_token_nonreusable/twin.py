"""twin for agent/redact.py:_mask_token_nonreusable."""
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
    PY_FN = "_mask_token_nonreusable"
    C_FN = "_mask_token_nonreusable"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._mask_token_nonreusable
            a = f("ghp_1234567890abcdef")
            b = f("")
            return "%d:%s:%d:%s" % (len(a), a.startswith(chr(171) + "redacted:"), len(b), b.startswith(chr(171) + "redacted-secret"))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
