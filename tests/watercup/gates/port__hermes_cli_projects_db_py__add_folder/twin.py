"""twin for hermes_cli/projects_db.py:add_folder."""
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
    PY_FN = "add_folder"
    C_FN = "projects_db_add_folder"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-proj-"))
            conn = mod.connect(d / "projects.db")
            pid = mod.create_project(conn, name="Alpha")
            exp = mod._normalize_path(str(d / "repo"))
            ret = mod.add_folder(conn, pid, str(d / "repo"))
            proj = mod.get_project(conn, pid)
            mod.add_folder(conn, pid, str(d / "repo"), label="L")
            proj2 = mod.get_project(conn, pid)
            return "%s:%d:%s:%s:%d" % (ret == exp, len(proj.folders), proj.folders[0].is_primary, proj2.folders[0].label, len(proj2.folders))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
