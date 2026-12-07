"""twin for hermes_cli/kanban_db.py:_append_event."""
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
    PY_FN = "_append_event"
    C_FN = "_append_event"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import sqlite3 as _sq
        conn = _sq.connect(":memory:")
        conn.row_factory = _sq.Row
        conn.execute("CREATE TABLE tasks (id TEXT PRIMARY KEY, status TEXT, current_run_id INTEGER)")
        conn.execute("CREATE TABLE task_links (parent_id TEXT, child_id TEXT)")
        conn.execute("CREATE TABLE task_events (id INTEGER PRIMARY KEY AUTOINCREMENT, task_id TEXT, run_id INTEGER, kind TEXT, payload TEXT, created_at INTEGER)")
        for row in (fx.get("tasks") or []):
            conn.execute("INSERT INTO tasks (id, status, current_run_id) VALUES (?, ?, ?)", (row.get("id"), row.get("status"), row.get("current_run_id")))
        for row in (fx.get("links") or []):
            conn.execute("INSERT INTO task_links (parent_id, child_id) VALUES (?, ?)", (row.get("parent_id"), row.get("child_id")))
        for row in (fx.get("events") or []):
            _pl = row.get("payload")
            conn.execute("INSERT INTO task_events (task_id, run_id, kind, payload, created_at) VALUES (?, ?, ?, ?, ?)", (row.get("task_id"), row.get("run_id"), row.get("kind"), json.dumps(_pl) if isinstance(_pl, dict) else _pl, row.get("created_at") or 0))
        conn.commit()
        self._fn(conn, fx.get("task_id") or "t1", fx.get("kind") or "commented", fx.get("payload"))
        row = conn.execute("SELECT kind, task_id FROM task_events ORDER BY id DESC LIMIT 1").fetchone()
        return "%s:%s" % (row["kind"], row["task_id"]) if row else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
