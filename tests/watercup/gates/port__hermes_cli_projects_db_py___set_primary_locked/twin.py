"""twin for hermes_cli/projects_db.py:_set_primary_locked."""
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
    PY_FN = "_set_primary_locked"
    C_FN = "set_primary_locked"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-proj-"))
            conn = mod.connect(d / "projects.db")
            fa = str(d / "a")
            fb = str(d / "b")
            pid = mod.create_project(conn, name="Alpha", folders=[fa, fb])
            nfb = mod._normalize_path(fb)
            mod._set_primary_locked(conn, pid, nfb)
            proj = mod.get_project(conn, pid)
            return "%s:%s:%s" % (proj.primary_path == nfb, proj.folders[0].path == nfb, proj.folders[0].is_primary)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
