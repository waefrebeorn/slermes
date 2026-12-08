"""twin for agent/verification_evidence.py:_prune_old_events."""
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
    PY_FN = "_prune_old_events"
    C_FN = "_prune_old_events"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        conn = sqlite3.connect(":memory:")
        self._mod._ensure_schema(conn)
        now = datetime.now(timezone.utc).isoformat()
        conn.execute("INSERT INTO verification_events(created_at, session_id, cwd, root, command, canonical_command, kind, scope, status, exit_code, output_summary) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)", (now, "s", ".", "r", "pytest", "pytest", "test", "full", "passed", 0, ""))
        conn.commit()
        self._fn(conn, session_id="s", root="r")
        n = conn.execute("SELECT COUNT(*) FROM verification_events").fetchone()[0]
        return str(n)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
