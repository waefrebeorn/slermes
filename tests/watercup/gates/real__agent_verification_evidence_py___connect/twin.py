"""twin for agent/verification_evidence.py:_connect."""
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
    PY_FN = "_connect"
    C_FN = "_connect"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        self._mod._db_path = lambda: Path(tempfile.mkdtemp()) / "ve.db"
        r = self._fn()
        n = r.execute("SELECT COUNT(*) FROM sqlite_master WHERE type = 'table'").fetchone()[0]
        r.close()
        return str(n)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
