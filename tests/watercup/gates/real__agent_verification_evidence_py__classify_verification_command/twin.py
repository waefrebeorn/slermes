"""twin for agent/verification_evidence.py:classify_verification_command."""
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
    PY_FN = "classify_verification_command"
    C_FN = "classify_verification_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            # Strengthened: the generated twin called the live
            # function with cwd=".", whose _project_facts()
            # returns None in the sandbox (always None). Stub
            # _project_facts with the fixture facts (or None)
            # and render kind|scope|status|canonical.
            self._mod._project_facts = lambda cwd=None: fx.get("facts")
            r = self._fn(fx.get("command") or "",
                         cwd=fx.get("cwd") or ".",
                         session_id=fx.get("session_id"),
                         exit_code=int(fx.get("exit_code") or 0),
                         output=fx.get("output") or "")
            if r is None:
                return "None"
            return "%s|%s|%s|%s" % (r.kind, r.scope, r.status, r.canonical_command)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
