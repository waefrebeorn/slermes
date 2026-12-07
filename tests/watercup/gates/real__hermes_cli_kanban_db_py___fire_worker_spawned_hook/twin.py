"""twin for hermes_cli/kanban_db.py:_fire_worker_spawned_hook."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db.py"
    PY_FN = "_fire_worker_spawned_hook"
    C_FN = "_fire_worker_spawned_hook"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import sqlite3 as _sq, tempfile as _tf
        from hermes_cli.kanban_db_connect import connect as _kconnect
        _tdb = Path(_tf.mkdtemp()) / "board.db"
        conn = _kconnect(_tdb)
        conn.row_factory = _sq.Row
        for row in (fx.get("tasks") or []):
            cols = ["id", "title", "assignee", "status", "created_by", "created_at", "started_at", "completed_at", "workspace_kind", "workspace_path", "current_run_id", "claim_lock", "claim_expires"]
            vals = tuple((row.get(c) if row.get(c) is not None else (1000 if c == "created_at" else ("scratch" if c == "workspace_kind" else ("task" if c == "title" else None)))) for c in cols)
            conn.execute("INSERT INTO tasks (%s) VALUES (%s)" % (", ".join(cols), ", ".join("?" * len(cols))), vals)
        conn.commit()
        mod = self._mod
        saved_consumed = mod._kanban_observer_consumed
        try:
            mod._kanban_observer_consumed = lambda event: False
            task = types.SimpleNamespace(id="t1", assignee="w1")
            mod._fire_worker_spawned_hook(conn, task, "/ws", 4242)
            return "skipped"
        finally:
            mod._kanban_observer_consumed = saved_consumed

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
