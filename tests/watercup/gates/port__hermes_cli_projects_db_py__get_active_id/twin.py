"""twin for hermes_cli/projects_db.py:get_active_id."""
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
    PY_FN = "get_active_id"
    C_FN = "projects_db_get_active_id"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-proj-"))
            conn = mod.connect(d / "projects.db")
            fresh = mod.get_active_id(conn)
            pid = mod.create_project(conn, name="Alpha")
            mod.set_active(conn, pid)
            got = mod.get_active_id(conn)
            return "%s:%s" % (fresh is None, got == pid)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
