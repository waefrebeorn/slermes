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
        conn = sqlite3.connect(":memory:")
        self._mod._ensure_schema(conn)
        self._mod._connect = lambda: conn
        ev_cls = vars(self._mod).get("VerificationEvidence")
        ev = ev_cls(command="pytest -q", canonical_command="pytest", kind="test", scope="full", status="passed", exit_code=0, cwd=".", root="r", session_id="s", output_summary="")
        r = self._fn(ev)
        return "%s:%s:%s" % (r.get("status"), r.get("kind"), r.get("id"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
