"""twin for agent/verification_evidence.py:record_verify_run."""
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
    PY_FN = "record_verify_run"
    C_FN = "record_verify_run"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        conn = sqlite3.connect(":memory:")
        self._mod._ensure_schema(conn)
        self._mod._connect = lambda: conn
        self._mod._ledger_enabled = lambda: True
        r = self._fn(root=".", session_id="s", ok=True)
        return "None" if r is None else "%s:%s:%s" % (r.get("status"), r.get("kind"), r.get("session_id"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
