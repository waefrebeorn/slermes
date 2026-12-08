"""twin for agent/verification_evidence.py:_ensure_schema."""
import json
import os
import sqlite3
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/verification_evidence.py"
    PY_FN = "_ensure_schema"
    C_FN = "_ensure_schema"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        conn = sqlite3.connect(":memory:")
        self._fn(conn)
        row = conn.execute("SELECT value FROM meta WHERE key = 'schema_version'").fetchone()
        return str(row[0] if row else None)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
