"""twin for agent/verification_evidence.py:_insert_evidence."""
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
    PY_FN = "_insert_evidence"
    C_FN = "_insert_evidence"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            # Strengthened: the generated twin forced one fixed
            # evidence object for every input. Construct the
            # VerificationEvidence from the fixture, stub
            # _db_path to a fresh temp sqlite DB, insert, and
            # render the evidence projection (id/created_at are
            # store-specific and excluded).
            import tempfile
            from pathlib import Path as _P
            tmp = tempfile.mkdtemp(prefix="wc_ins_")
            self._mod._db_path = lambda: _P(tmp) / "verification_evidence.db"
            ev_cls = vars(self._mod)["VerificationEvidence"]
            ev = ev_cls(
                command=fx.get("command") or "",
                canonical_command=fx.get("canonical_command") or "",
                kind=fx.get("kind") or "test",
                scope=fx.get("scope") or "full",
                status=fx.get("status") or "passed",
                exit_code=int(fx.get("exit_code") or 0),
                cwd=fx.get("cwd") or ".",
                root=fx.get("root") or "r",
                session_id=fx.get("session_id") or "default",
                output_summary=fx.get("output_summary") or "",
            )
            r = self._fn(ev)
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
