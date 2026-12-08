"""twin for agent/verification_evidence.py:verification_status."""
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
    PY_FN = "verification_status"
    C_FN = "verification_status"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        conn = sqlite3.connect(":memory:")
        self._mod._ensure_schema(conn)
        self._mod._connect = lambda: conn
        self._mod._ledger_enabled = lambda: True
        self._mod._project_facts = lambda _cwd: {"root": "r"}
        r = self._fn(session_id="s", cwd=".")
        return "%s:%s" % (r.get("status"), r.get("evidence"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
