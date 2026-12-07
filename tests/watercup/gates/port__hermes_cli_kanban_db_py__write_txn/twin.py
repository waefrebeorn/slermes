"""twin for hermes_cli/kanban_db.py:write_txn."""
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
    PY_FN = "write_txn"
    C_FN = "write_txn"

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
        for row in (fx.get("events") or []):
            conn.execute("INSERT INTO task_events (task_id, kind, payload, created_at) VALUES (?, ?, ?, ?)", (row.get("task_id"), row.get("kind"), json.dumps(row.get("payload") or {}), row.get("created_at") or 0))
        for row in (fx.get("comments") or []):
            conn.execute("INSERT INTO task_comments (task_id, author, body, created_at) VALUES (?, ?, ?, ?)", (row.get("task_id"), row.get("author"), row.get("body"), row.get("created_at") or 1000))
        for row in (fx.get("attachments") or []):
            conn.execute("INSERT INTO task_attachments (id, task_id, filename, stored_path, content_type, size, uploaded_by, created_at) VALUES (?, ?, ?, ?, ?, ?, ?, ?)", (row.get("id"), row.get("task_id"), row.get("filename"), row.get("stored_path"), row.get("content_type"), row.get("size") or 0, row.get("uploaded_by"), 1000))
        conn.commit()
        from hermes_cli.kanban_db_connect import write_txn as _wtxn
        if fx.get("nested"):
            try:
                with _wtxn(conn):
                    with _wtxn(conn):
                        pass
                return "inner-ok"
            except RuntimeError:
                return "raise:RuntimeError"
        with _wtxn(conn):
            conn.execute("INSERT INTO tasks (id, title, status, created_at, workspace_kind) VALUES (?, ?, ?, ?, ?)", ("wx", "W", "todo", 1000, "scratch"))
        row = conn.execute("SELECT 1 FROM tasks WHERE id = ?", ("wx",)).fetchone()
        return "committed" if row else "missing"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
