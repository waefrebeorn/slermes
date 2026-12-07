"""twin for hermes_cli/kanban_db.py:store_attachment_bytes."""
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
    PY_FN = "store_attachment_bytes"
    C_FN = "store_attachment_bytes"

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
        import tempfile as _tf
        adir = Path(_tf.mkdtemp())
        saved_dir = mod.task_attachments_dir
        try:
            mod.task_attachments_dir = lambda task_id, board=None: adir
            aid = self._fn(conn, fx.get("task_id") or "t1", fx.get("filename") or "a.txt", b"abc")
            exists = "yes" if (adir / (fx.get("filename") or "a.txt")).exists() else "no"
            return "%s|%s" % (aid, exists)
        finally:
            mod.task_attachments_dir = saved_dir

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
