"""twin for tools/terminal_tool.py:_current_session_profile."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/terminal_tool.py"
    PY_FN = "_current_session_profile"
    C_FN = "_current_session_profile"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("gateway.session_context")
        stub.get_session_env = lambda name, default="": ""
        saved = sys.modules.get("gateway.session_context")
        try:
            sys.modules["gateway.session_context"] = stub
            return str(self._fn() or "")
        finally:
            if saved is None:
                sys.modules.pop("gateway.session_context", None)
            else:
                sys.modules["gateway.session_context"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
