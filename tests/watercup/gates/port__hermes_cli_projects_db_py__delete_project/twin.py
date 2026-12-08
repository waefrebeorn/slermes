"""twin for hermes_cli/projects_db.py:delete_project."""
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
    PY_FN = "delete_project"
    C_FN = "projects_db_delete_project"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-proj-"))
            conn = mod.connect(d / "projects.db")
            pid = mod.create_project(conn, name="Alpha", folders=[str(d / "repo")])
            r1 = mod.delete_project(conn, pid)
            gone = mod.get_project(conn, pid)
            nf = conn.execute("SELECT COUNT(*) FROM project_folders").fetchone()[0]
            r2 = mod.delete_project(conn, pid)
            return "%s:%s:%d:%s" % (r1, gone is None, nf, r2)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
