"""twin for hermes_cli/projects_db.py:project_for_path."""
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
    PY_FN = "project_for_path"
    C_FN = "projects_db_project_for_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-proj-"))
            conn = mod.connect(d / "projects.db")
            base = d / "outer"
            mod.create_project(conn, name="Alpha", folders=[str(base)])
            mod.create_project(conn, name="Beta", folders=[str(base / "inner")])
            a = mod.project_for_path(conn, str(base / "inner" / "deep"))
            b = mod.project_for_path(conn, str(base / "file.txt"))
            c = mod.project_for_path(conn, str(d / "elsewhere"))
            return "%s:%s:%s" % (a.slug if a else "-", b.slug if b else "-", c is None)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
