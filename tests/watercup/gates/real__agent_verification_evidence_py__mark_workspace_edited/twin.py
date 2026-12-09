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
        try:
            # Strengthened: the generated twin forced one fixed
            # call (session "s", paths ["a.py"]) for every input.
            # Stub seams with fixture values and a fresh temp
            # sqlite DB; render sid|comma-joined changed_paths
            # from the returned dict (fresh DB: stored merge
            # equals this call's sorted set).
            import tempfile
            from pathlib import Path as _P
            tmp = tempfile.mkdtemp(prefix="wc_mark_")
            self._mod._db_path = lambda: _P(tmp) / "verification_evidence.db"
            self._mod._ledger_enabled = lambda: bool(fx.get("ledger", True))
            self._mod._project_facts = lambda cwd=None: fx.get("facts")
            r = self._fn(session_id=fx.get("session_id"),
                         cwd=fx.get("cwd") or ".",
                         paths=fx.get("paths"))
            if r is None:
                return "None"
            return "%s|%s" % (r.get("session_id"), ",".join(r.get("changed_paths") or []))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
