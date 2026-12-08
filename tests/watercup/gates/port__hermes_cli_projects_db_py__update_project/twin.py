"""twin for hermes_cli/projects_db.py:update_project."""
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
    PY_FN = "update_project"
    C_FN = "projects_db_update_project"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-proj-"))
            conn = mod.connect(d / "projects.db")
            pid = mod.create_project(conn, name="Alpha")
            u1 = mod.update_project(conn, pid, name=" Beta ")
            p1 = mod.get_project(conn, pid)
            u2 = mod.update_project(conn, pid, icon="star")
            p2 = mod.get_project(conn, pid)
            u3 = mod.update_project(conn, pid, icon="")
            p3 = mod.get_project(conn, pid)
            u4 = mod.update_project(conn, "missing", name="X")
            u5 = mod.update_project(conn, pid)
            return "%s:%s:%s:%s:%s:%s:%s" % (u1, p1.name, p1.slug, p2.icon, p3.icon is None, u4, u5)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
