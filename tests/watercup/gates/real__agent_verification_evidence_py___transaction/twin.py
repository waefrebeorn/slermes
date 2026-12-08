"""twin for agent/verification_evidence.py:_transaction."""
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
    PY_FN = "_transaction"
    C_FN = "_transaction"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        conn = sqlite3.connect(":memory:")
        self._mod._ensure_schema(conn)
        self._mod._connect = lambda: conn
        with self._fn() as c:
            c.execute("CREATE TABLE t(x)")
        return "ok"


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
