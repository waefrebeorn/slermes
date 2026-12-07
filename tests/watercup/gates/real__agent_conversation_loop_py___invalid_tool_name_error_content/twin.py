"""twin for agent/conversation_loop.py:_invalid_tool_name_error_content."""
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
    PY_FN = "_invalid_tool_name_error_content"
    C_FN = "_invalid_tool_name_error_content"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("name") or "", fx.get("valid_tool_names") or {"f"})
        return str(r)[:20]

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
