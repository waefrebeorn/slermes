"""twin for hermes_cli/kanban_db.py:complete_task."""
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
    PY_FN = "complete_task"
    C_FN = "complete_task"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import sqlite3 as _sq, tempfile as _tf
        from hermes_cli.kanban_db_connect import connect as _kconnect
        _tdb = Path(_tf.mkdtemp()) / "board.db"
        conn = _kconnect(_tdb)
        conn.row_factory = _sq.Row
        for row in (fx.get("tasks") or []):
            cols = ["id", "title", "assignee", "status", "created_by", "created_at", "workspace_kind", "current_run_id", "claim_lock"]
            vals = tuple((row.get(c) if row.get(c) is not None else (1000 if c == "created_at" else ("scratch" if c == "workspace_kind" else ("task" if c == "title" else None)))) for c in cols)
            conn.execute("INSERT INTO tasks (%s) VALUES (%s)" % (", ".join(cols), ", ".join("?" * len(cols))), vals)
        for row in (fx.get("links") or []):
            conn.execute("INSERT INTO task_links (parent_id, child_id) VALUES (?, ?)", (row.get("parent_id"), row.get("child_id")))
        for row in (fx.get("runs") or []):
            cols = ["id", "task_id", "profile", "status", "started_at", "ended_at"]
            conn.execute("INSERT INTO task_runs (%s) VALUES (%s)" % (", ".join(cols), ", ".join("?" * len(cols))), tuple(row.get(c) for c in cols))
        conn.commit()
        ok = self._fn(conn, fx.get("task_id") or "t1", result="ok", fire_lifecycle_hook=False)
        row = conn.execute("SELECT status FROM tasks WHERE id = ?", (fx.get("task_id") or "t1",)).fetchone()
        return "%s|%s" % (ok, row["status"] if row else "none")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
