"""twin for hermes_cli/projects_db.py:remove_folder."""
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
    PY_FN = "remove_folder"
    C_FN = "projects_db_remove_folder"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-proj-"))
            conn = mod.connect(d / "projects.db")
            pid = mod.create_project(conn, name="Alpha", folders=[str(d / "a"), str(d / "b")])
            ra = mod.remove_folder(conn, pid, str(d / "b"))
            proj1 = mod.get_project(conn, pid)
            rb = mod.remove_folder(conn, pid, str(d / "a"))
            proj2 = mod.get_project(conn, pid)
            rc = mod.remove_folder(conn, pid, str(d / "a"))
            return "%s:%d:%s:%s:%s" % (ra, len(proj1.folders), rb, proj2.primary_path is None, rc)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
