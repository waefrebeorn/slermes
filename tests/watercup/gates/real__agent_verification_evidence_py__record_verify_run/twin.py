"""twin for agent/verification_evidence.py:record_verify_run."""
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
    PY_FN = "record_verify_run"
    C_FN = "record_verify_run"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            # Strengthened: the generated twin forced one fixed
            # call (root ".", session "s", ok=True) for every
            # input. Stub seams with fixture values and a fresh
            # temp sqlite DB; render the evidence projection.
            import tempfile
            from pathlib import Path as _P
            tmp = tempfile.mkdtemp(prefix="wc_vrun_")
            self._mod._db_path = lambda: _P(tmp) / "verification_evidence.db"
            self._mod._ledger_enabled = lambda: bool(fx.get("ledger", True))
            self._mod._project_facts = lambda cwd=None: fx.get("facts")
            kw = {}
            if "command" in fx:
                kw["command"] = fx.get("command")
            if "scope" in fx:
                kw["scope"] = fx.get("scope")
            if "output" in fx:
                kw["output"] = fx.get("output") or ""
            r = self._fn(root=fx.get("root") or ".",
                         session_id=fx.get("session_id"),
                         ok=bool(fx.get("ok")), **kw)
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
