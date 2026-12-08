"""twin for tools/computer_use/cua_backend.py:_clear_active_target."""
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
    PY_FN = "_clear_active_target"
    C_FN = "_clear_active_target"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Backend = vars(mod).get("CuaDriverBackend")
            obj = object.__new__(Backend)
            obj._active_pid = 7
            obj._active_window_id = 8
            obj._last_app = "app"
            obj._last_target = {"pid": 7}
            obj._snapshot_tokens = {1: "tok"}
            obj._clear_active_target()
            return "%s:%s:%s:%d" % (obj._active_pid is None, obj._last_target is None, obj._snapshot_tokens == {}, len(obj._snapshot_tokens))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
