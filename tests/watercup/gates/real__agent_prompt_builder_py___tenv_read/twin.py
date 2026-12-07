"""twin for agent/prompt_builder.py:_tenv_read."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/prompt_builder.py"
    PY_FN = "_tenv_read"
    C_FN = "_tenv_read"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("tools.terminal_scope")
        stub.terminal_env = lambda name, default="": "val"
        saved = sys.modules.get("tools.terminal_scope")
        try:
            sys.modules["tools.terminal_scope"] = stub
            return str(self._fn("TERMINAL_ENV"))
        finally:
            if saved is None:
                sys.modules.pop("tools.terminal_scope", None)
            else:
                sys.modules["tools.terminal_scope"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
