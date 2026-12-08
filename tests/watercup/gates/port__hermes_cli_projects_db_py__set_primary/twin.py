"""twin for hermes_cli/projects_db.py:set_primary."""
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
    PY_FN = "set_primary"
    C_FN = "projects_db_set_primary"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-proj-"))
            conn = mod.connect(d / "projects.db")
            pid = mod.create_project(conn, name="Alpha", folders=[str(d / "a"), str(d / "b")])
            r1 = mod.set_primary(conn, pid, str(d / "b"))
            proj = mod.get_project(conn, pid)
            r2 = mod.set_primary(conn, pid, str(d / "nope"))
            return "%s:%s:%s" % (r1, proj.primary_path == mod._normalize_path(str(d / "b")), r2)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
