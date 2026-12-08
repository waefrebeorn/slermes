"""twin for agent/redact.py:_key_has_secret_keyword."""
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
    PY_FN = "_key_has_secret_keyword"
    C_FN = "_key_has_secret_keyword"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._key_has_secret_keyword
            return "%s:%s:%s:%s" % (f("API_KEY"), f("KEYBOARD"), f("dbpassword"), f("PGPASSWORD"))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
