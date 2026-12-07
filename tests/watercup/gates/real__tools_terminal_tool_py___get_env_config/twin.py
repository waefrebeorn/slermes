"""twin for tools/terminal_tool.py:_get_env_config."""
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
    PY_FN = "_get_env_config"
    C_FN = "_get_env_config"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_ensure_terminal_env_bridged", None)
        try:
            if saved is not None:
                mod._ensure_terminal_env_bridged = lambda: None
            r = self._fn()
            return str(r.get("env_type")) if isinstance(r, dict) else str(r)
        finally:
            if saved is not None:
                mod._ensure_terminal_env_bridged = saved


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
