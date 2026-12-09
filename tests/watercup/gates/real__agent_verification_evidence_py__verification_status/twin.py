"""twin for agent/verification_evidence.py:verification_status."""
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
    PY_FN = "verification_status"
    C_FN = "verification_status"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            # Strengthened: the generated twin forced one empty
            # query (session "s", no rows) for every input.
            # Stub seams, seed a fresh temp DB via the module's
            # own record/mark entry points, then query
            # verification_status. Render
            # status|evidence-kind:status-or-None|changed_paths.
            import tempfile
            from pathlib import Path as _P
            tmp = tempfile.mkdtemp(prefix="wc_status_")
            self._mod._db_path = lambda: _P(tmp) / "verification_evidence.db"
            self._mod._ledger_enabled = lambda: bool(fx.get("ledger", True))
            self._mod._project_facts = lambda cwd=None: fx.get("facts")
            facts = fx.get("facts") or {}
            vc = facts.get("verifyCommands") or []
            for op in fx.get("seed") or []:
                if op.get("op") == "record":
                    self._mod.record_terminal_result(
                        command=op.get("command") or "", cwd=".",
                        session_id=op.get("session_id"),
                        exit_code=int(op.get("exit_code") or 0),
                        output=op.get("output") or "")
                elif op.get("op") == "mark":
                    self._mod.mark_workspace_edited(
                        session_id=op.get("session_id"), cwd=".",
                        paths=op.get("paths"))
            r = self._fn(session_id=fx.get("session_id"), cwd=".")
            ev = r.get("evidence")
            evs = "None" if ev is None else "%s:%s" % (ev.get("kind"), ev.get("status"))
            return "%s|%s|%s" % (r.get("status"), evs, ",".join(r.get("changed_paths") or []))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
