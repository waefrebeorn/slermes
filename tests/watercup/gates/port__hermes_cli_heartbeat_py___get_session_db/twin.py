"""twin for hermes_cli/heartbeat.py:_get_session_db."""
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
    PY_MODULE = "hermes_cli/heartbeat.py"
    PY_FN = "_get_session_db"
    C_FN = "_get_session_db"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import importlib as _il
            goals = _il.import_module("hermes_cli.goals")
            orig = goals._get_session_db
            try:
                goals._get_session_db = lambda: "probe-db"
                v = self._mod._get_session_db()
                return "%s:%s" % (v, v is not None)
            finally:
                goals._get_session_db = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
