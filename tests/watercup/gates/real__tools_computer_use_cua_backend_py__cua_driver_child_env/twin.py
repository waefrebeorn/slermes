"""twin for tools/computer_use/cua_backend.py:cua_driver_child_env."""
import io
import json
import logging
import os
import queue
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
    PY_MODULE = "tools/computer_use/cua_backend.py"
    PY_FN = "cua_driver_child_env"
    C_FN = "cua_driver_child_env"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            mod._computer_use_cfg = lambda: {}
            base = {"PATH": "p1"}
            out = mod.cua_driver_child_env(base)
            var = vars(mod)["_CUA_TELEMETRY_ENV_VAR"]
            return "%s:%s:%d" % (out.get(var), out.get("PATH"), len(base))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
