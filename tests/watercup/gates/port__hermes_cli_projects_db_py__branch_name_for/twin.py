"""twin for hermes_cli/projects_db.py:branch_name_for."""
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
    PY_FN = "branch_name_for"
    C_FN = "projects_db_branch_name_for"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Proj = vars(mod).get("Project")
            proj = Proj(id="p_1", slug="alpha", name="Alpha", created_at=1)
            a = mod.branch_name_for(proj, "t123", title="Fix Login Bug!")
            b = mod.branch_name_for(proj, "t123")
            return "%s|%s" % (a, b)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
