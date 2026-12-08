"""twin for tools/computer_use/cua_backend.py:_cua_configured_permission_mode."""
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
    PY_FN = "_cua_configured_permission_mode"
    C_FN = "_cua_configured_permission_mode"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            mod._computer_use_cfg = lambda: {}
            a = mod._cua_configured_permission_mode()
            mod._computer_use_cfg = lambda: {"permission_mode": "bounded"}
            b = mod._cua_configured_permission_mode()
            mod._computer_use_cfg = lambda: {"permission_mode": "UNRESTRICTED"}
            c = mod._cua_configured_permission_mode()
            mod._computer_use_cfg = lambda: {"permission_mode": " Bounded "}
            d = mod._cua_configured_permission_mode()
            return "%s|%s|%s|%s" % (a, b, c, d)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
