"""twin for hermes_cli/kanban_db.py:_inherit_notify_subs."""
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
    PY_FN = "_inherit_notify_subs"
    C_FN = "_inherit_notify_subs"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import sqlite3 as _sq
        conn = _sq.connect(":memory:")
        conn.row_factory = _sq.Row
        conn.execute("CREATE TABLE tasks (id TEXT PRIMARY KEY, title TEXT, body TEXT, assignee TEXT, status TEXT, priority INTEGER, created_by TEXT, created_at INTEGER, started_at INTEGER, completed_at INTEGER, workspace_kind TEXT, workspace_path TEXT, claim_lock TEXT, claim_expires INTEGER, tenant TEXT, branch_name TEXT, project_id TEXT, result TEXT, idempotency_key TEXT, consecutive_failures INTEGER, worker_pid INTEGER, last_failure_error TEXT, max_runtime_seconds INTEGER, last_heartbeat_at INTEGER, current_run_id INTEGER, workflow_template_id TEXT, current_step_key TEXT, skills TEXT, model_override TEXT, provider_override TEXT, reasoning_effort TEXT, max_retries INTEGER, goal_mode INTEGER, goal_max_turns INTEGER, session_id TEXT, block_kind TEXT, block_recurrences INTEGER)")
        conn.execute("CREATE TABLE task_links (parent_id TEXT, child_id TEXT)")
        conn.execute("CREATE TABLE task_events (id INTEGER PRIMARY KEY AUTOINCREMENT, task_id TEXT, run_id INTEGER, kind TEXT, payload TEXT, created_at INTEGER)")
        conn.execute("CREATE TABLE task_runs (id INTEGER PRIMARY KEY, task_id TEXT, profile TEXT, step_key TEXT, status TEXT, claim_lock TEXT, claim_expires INTEGER, worker_pid INTEGER, max_runtime_seconds INTEGER, last_heartbeat_at INTEGER, started_at INTEGER, ended_at INTEGER, outcome TEXT, summary TEXT, metadata TEXT, error TEXT)")
        conn.execute("CREATE TABLE kanban_notify_subs (task_id TEXT, platform TEXT, chat_id TEXT, thread_id TEXT, user_id TEXT, user_id_alt TEXT, chat_type TEXT, notifier_profile TEXT, delivery_mode TEXT, delivery_metadata TEXT, created_at INTEGER, last_event_id INTEGER)")
        for row in (fx.get("tasks") or []):
            cols = ["id", "title", "assignee", "status", "created_by", "created_at", "workspace_kind", "current_run_id", "current_step_key"]
            conn.execute("INSERT INTO tasks (%s) VALUES (%s)" % (", ".join(cols), ", ".join("?" * len(cols))), tuple(row.get(c) for c in cols))
        for row in (fx.get("links") or []):
            conn.execute("INSERT INTO task_links (parent_id, child_id) VALUES (?, ?)", (row.get("parent_id"), row.get("child_id")))
        for row in (fx.get("runs") or []):
            cols = ["id", "task_id", "profile", "status", "started_at", "ended_at", "outcome", "summary"]
            conn.execute("INSERT INTO task_runs (%s) VALUES (%s)" % (", ".join(cols), ", ".join("?" * len(cols))), tuple(row.get(c) for c in cols))
        for row in (fx.get("subs") or []):
            conn.execute("INSERT INTO kanban_notify_subs (task_id, platform, chat_id, chat_type, created_at, last_event_id) VALUES (?, ?, ?, ?, ?, ?)", (row.get("task_id"), row.get("platform"), row.get("chat_id"), row.get("chat_type"), row.get("created_at") or 0, row.get("last_event_id") or 0))
        conn.commit()
        self._fn(conn, "child1", ["p1"])
        rows = conn.execute("SELECT chat_id FROM kanban_notify_subs WHERE task_id = ?", ("child1",)).fetchall()
        return ",".join(r["chat_id"] for r in rows) if rows else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
