"""twin for hermes_cli/kanban_db.py:reassign_task."""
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
    PY_FN = "reassign_task"
    C_FN = "reassign_task"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import sqlite3 as _sq, tempfile as _tf
        from hermes_cli.kanban_db_connect import connect as _kconnect
        _tdb = Path(_tf.mkdtemp()) / "board.db"
        conn = _kconnect(_tdb)
        conn.row_factory = _sq.Row
        for row in (fx.get("tasks") or []):
            cols = ["id", "title", "assignee", "status", "created_by", "created_at", "started_at", "completed_at", "workspace_kind", "current_run_id", "claim_lock", "claim_expires"]
            vals = tuple((row.get(c) if row.get(c) is not None else (1000 if c == "created_at" else ("scratch" if c == "workspace_kind" else ("task" if c == "title" else None)))) for c in cols)
            conn.execute("INSERT INTO tasks (%s) VALUES (%s)" % (", ".join(cols), ", ".join("?" * len(cols))), vals)
        for row in (fx.get("links") or []):
            conn.execute("INSERT INTO task_links (parent_id, child_id) VALUES (?, ?)", (row.get("parent_id"), row.get("child_id")))
        for row in (fx.get("runs") or []):
            cols = ["id", "task_id", "profile", "status", "started_at", "ended_at"]
            conn.execute("INSERT INTO task_runs (%s) VALUES (%s)" % (", ".join(cols), ", ".join("?" * len(cols))), tuple(row.get(c) for c in cols))
        for row in (fx.get("events") or []):
            conn.execute("INSERT INTO task_events (task_id, kind, payload, created_at) VALUES (?, ?, ?, ?)", (row.get("task_id"), row.get("kind"), json.dumps(row.get("payload") or {}), row.get("created_at") or 0))
        for row in (fx.get("comments") or []):
            conn.execute("INSERT INTO task_comments (task_id, author, body, created_at) VALUES (?, ?, ?, ?)", (row.get("task_id"), row.get("author"), row.get("body"), row.get("created_at") or 1000))
        conn.commit()
        ok = self._fn(conn, fx.get("task_id") or "t1", fx.get("profile") or "newprof")
        row = conn.execute("SELECT assignee FROM tasks WHERE id = ?", (fx.get("task_id") or "t1",)).fetchone()
        return "%s|%s" % (ok, row["assignee"] if row else "none")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
