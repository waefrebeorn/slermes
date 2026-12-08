"""twin for tools/computer_use/cua_backend.py:_action."""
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
    PY_FN = "_action"
    C_FN = "_action"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Backend = vars(mod).get("CuaDriverBackend")
            obj = object.__new__(Backend)
            class _Sess:
                def __init__(self):
                    self.calls = []
                    self.props = set()
                    self.caps = set()
                def supports_input_property(self, tool, prop):
                    return (tool, prop) in self.props
                def supports_capability(self, cap, tool=None):
                    return (cap, tool) in self.caps
                def call_tool(self, name, args):
                    self.calls.append((name, dict(args)))
                    return {"data": {"message": "did it"}, "isError": False, "structuredContent": {}}
            obj._session = _Sess()
            obj._session_id = "sess-9"
            obj._snapshot_tokens = {3: "tok-3"}
            obj._session.props = {("click", "element_token"), ("click", "element_index")}
            r1 = obj._action("click", {"element_index": 3})
            a1 = obj._session.calls[-1][1]
            obj._session.props = {("click", "element_token")}
            r2 = obj._action("click", {"element_index": 3})
            a2 = obj._session.calls[-1][1]
            obj._snapshot_tokens = {}
            r3 = obj._action("click", {"element_index": 5})
            return "%s:%s:%s:%s:%s:%s:%s:%s" % (r1.ok, r1.action, a1.get("element_token"), a1.get("session"), "element_index" in a2, a2.get("element_token"), r3.ok, r3.code)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
