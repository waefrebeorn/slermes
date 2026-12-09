"""twin for agent/verification_evidence.py:record_terminal_result."""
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
    PY_FN = "record_terminal_result"
    C_FN = "record_terminal_result"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            # Strengthened: the generated twin called with an
            # empty command (always None). Stub the seams the
            # sandbox cannot provide: _ledger_enabled (fixture
            # flag), _project_facts (fixture facts), _db_path
            # (fresh temp sqlite file). Render a field subset
            # of the returned evidence dict.
            import tempfile
            from pathlib import Path as _P
            tmp = tempfile.mkdtemp(prefix="wc_rec_")
            self._mod._db_path = lambda: _P(tmp) / "verification_evidence.db"
            self._mod._ledger_enabled = lambda: bool(fx.get("ledger", True))
            self._mod._project_facts = lambda cwd=None: fx.get("facts")
            r = self._fn(command=fx.get("command") or "",
                         cwd=fx.get("cwd") or ".",
                         session_id=fx.get("session_id"),
                         exit_code=int(fx.get("exit_code") or 0),
                         output=fx.get("output") or "")
            if r is None:
                return "None"
            return "%s|%s|%s|%s|%s|%s" % (r.get("kind"), r.get("scope"),
                                          r.get("status"), r.get("exit_code"),
                                          r.get("session_id"), r.get("canonical_command"))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
