"""twin for hermes_cli/projects_db.py:_unique_slug."""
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
    PY_FN = "_unique_slug"
    C_FN = "unique_slug"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-proj-"))
            conn = mod.connect(d / "projects.db")
            a = mod._unique_slug(conn, "alpha")
            mod.create_project(conn, name="Alpha")
            b = mod._unique_slug(conn, "alpha")
            mod.create_project(conn, name="Alpha")
            c = mod._unique_slug(conn, "alpha")
            return "%s:%s:%s" % (a, b, c)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
