"""twin for agent/tool_dispatch_helpers.py:make_tool_result_message."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/tool_dispatch_helpers.py"
    PY_FN = "make_tool_result_message"
    C_FN = "make_tool_result_message"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("name") or "read_file", fx.get("content") or "hello", fx.get("id") or "call_1")
        return "%s:%s:%s:%s" % (r.get("role"), r.get("tool_name"), r.get("content"), r.get("tool_call_id"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
