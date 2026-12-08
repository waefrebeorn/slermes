"""twin for hermes_cli/projects_db.py:record_discovered_repos."""
import json
import logging
import os
import re
import sqlite3
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/projects_db.py"
    PY_FN = "record_discovered_repos"
    C_FN = "projects_db_record_discovered_repos"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-proj-"))
            conn = mod.connect(d / "projects.db")
            n1 = mod.record_discovered_repos(conn, [(str(d / "r1"), "One"), (str(d / "r2"), None)])
            n2 = mod.record_discovered_repos(conn, [(str(d / "r1"), "Uno")])
            rows = mod.list_discovered_repos(conn)
            return "%d:%d:%s" % (n1, len(rows), ",".join(sorted(r["label"] for r in rows)))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
