"""twin for agent/verification_evidence.py:mark_workspace_edited."""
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
    PY_FN = "mark_workspace_edited"
    C_FN = "mark_workspace_edited"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        conn = sqlite3.connect(":memory:")
        self._mod._ensure_schema(conn)
        self._mod._connect = lambda: conn
        self._mod._ledger_enabled = lambda: True
        self._mod._project_facts = lambda _cwd: {"root": "r"}
        r = self._fn(session_id="s", cwd=".", paths=["a.py"])
        return "None" if r is None else "%s:%s:%s" % (r.get("session_id"), r.get("root"), r.get("changed_paths"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
