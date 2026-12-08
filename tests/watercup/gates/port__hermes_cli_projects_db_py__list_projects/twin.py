"""twin for hermes_cli/projects_db.py:list_projects."""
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
    PY_FN = "list_projects"
    C_FN = "projects_db_list_projects"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-proj-"))
            conn = mod.connect(d / "projects.db")
            mod.create_project(conn, name="Alpha")
            pb = mod.create_project(conn, name="Beta")
            mod.archive_project(conn, pb)
            act = mod.list_projects(conn)
            allp = mod.list_projects(conn, include_archived=True)
            return "%s:%s:%d" % (",".join(sorted(p.slug for p in act)), ",".join(sorted(p.slug for p in allp)), len(allp))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
