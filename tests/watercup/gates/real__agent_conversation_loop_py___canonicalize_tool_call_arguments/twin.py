"""twin for agent/conversation_loop.py:_canonicalize_tool_call_arguments."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_loop.py"
    PY_FN = "_canonicalize_tool_call_arguments"
    C_FN = "_canonicalize_tool_call_arguments"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("arg_str") or "{\"b\": 1, \"a\": 2}"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
