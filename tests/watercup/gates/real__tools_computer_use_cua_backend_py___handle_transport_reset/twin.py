"""twin for tools/computer_use/cua_backend.py:_handle_transport_reset."""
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
    PY_FN = "_handle_transport_reset"
    C_FN = "_handle_transport_reset"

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
            obj._handle_transport_reset()
            return "%s:%d" % (obj._active_pid is None, len(obj._snapshot_tokens))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
