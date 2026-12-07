"""twin for hermes_cli/kanban_db.py:known_assignees."""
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
    PY_FN = "known_assignees"
    C_FN = "known_assignees"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import sqlite3 as _sq, tempfile as _tf
        from hermes_cli.kanban_db_connect import connect as _kconnect
        _tdb = Path(_tf.mkdtemp()) / "board.db"
        conn = _kconnect(_tdb)
        conn.row_factory = _sq.Row
        for row in (fx.get("tasks") or []):
            cols = ["id", "title", "assignee", "status", "created_by", "created_at", "workspace_kind", "current_run_id", "claim_lock", "claim_expires"]
            vals = tuple((row.get(c) if row.get(c) is not None else (1000 if c == "created_at" else ("scratch" if c == "workspace_kind" else ("task" if c == "title" else None)))) for c in cols)
            conn.execute("INSERT INTO tasks (%s) VALUES (%s)" % (", ".join(cols), ", ".join("?" * len(cols))), vals)
        for row in (fx.get("links") or []):
            conn.execute("INSERT INTO task_links (parent_id, child_id) VALUES (?, ?)", (row.get("parent_id"), row.get("child_id")))
        for row in (fx.get("runs") or []):
            cols = ["id", "task_id", "profile", "status", "started_at", "ended_at"]
            conn.execute("INSERT INTO task_runs (%s) VALUES (%s)" % (", ".join(cols), ", ".join("?" * len(cols))), tuple(row.get(c) for c in cols))
        for row in (fx.get("events") or []):
            conn.execute("INSERT INTO task_events (task_id, kind, payload, created_at) VALUES (?, ?, ?, ?)", (row.get("task_id"), row.get("kind"), json.dumps(row.get("payload") or {}), row.get("created_at") or 0))
        for row in (fx.get("attachments") or []):
            conn.execute("INSERT INTO task_attachments (id, task_id, filename, stored_path, content_type, size, uploaded_by, created_at) VALUES (?, ?, ?, ?, ?, ?, ?, ?)", (row.get("id"), row.get("task_id"), row.get("filename"), row.get("stored_path"), row.get("content_type"), row.get("size") or 0, row.get("uploaded_by"), 1000))
        conn.commit()
        mod = self._mod
        saved = mod.list_profiles_on_disk
        try:
            mod.list_profiles_on_disk = lambda: list(fx.get("on_disk") or [])
            r = self._fn(conn)
            return ",".join("%s:%s" % (d["name"], d["on_disk"]) for d in r)
        finally:
            mod.list_profiles_on_disk = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
