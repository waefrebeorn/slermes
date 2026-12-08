"""twin for tools/computer_use/cua_backend.py:_cua_telemetry_disabled."""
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
    PY_FN = "_cua_telemetry_disabled"
    C_FN = "_cua_telemetry_disabled"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            mod._computer_use_cfg = lambda: {}
            a = mod._cua_telemetry_disabled()
            mod._computer_use_cfg = lambda: {"cua_telemetry": True}
            b = mod._cua_telemetry_disabled()
            mod._computer_use_cfg = lambda: {"cua_telemetry": False}
            c = mod._cua_telemetry_disabled()
            return "%s:%s:%s" % (a, b, c)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
