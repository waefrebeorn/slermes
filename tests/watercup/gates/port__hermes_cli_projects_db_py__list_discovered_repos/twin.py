"""twin for hermes_cli/projects_db.py:list_discovered_repos."""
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
    PY_FN = "list_discovered_repos"
    C_FN = "projects_db_list_discovered_repos"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-proj-"))
            conn = mod.connect(d / "projects.db")
            mod.record_discovered_repos(conn, [(str(d / "r1"), "One"), (str(d / "r2"), None)])
            rows = mod.list_discovered_repos(conn)
            return "%s:%d" % (",".join(sorted(os.path.basename(r["root"]) for r in rows)), len(rows))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
