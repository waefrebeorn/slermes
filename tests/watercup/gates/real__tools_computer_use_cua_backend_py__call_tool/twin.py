"""twin for tools/computer_use/cua_backend.py:call_tool."""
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
    PY_FN = "call_tool"
    C_FN = "call_tool"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Backend = vars(mod).get("CuaDriverBackend")
            obj = object.__new__(Backend)
            class _Sess:
                def __init__(self):
                    self.calls = []
                def call_tool(self, name, args, timeout=30.0):
                    self.calls.append((name, dict(args), timeout))
                    return {"data": {}}
            obj._session_id = "sess-9"
            obj._session = _Sess()
            obj.call_tool("capture", {"x": 1}, timeout=7)
            obj.call_tool("capture", {"session": "mine"})
            c = obj._session.calls
            return "%s:%s:%s:%s" % (c[0][1].get("session"), c[0][2], c[1][1].get("session"), c[0][0])
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
