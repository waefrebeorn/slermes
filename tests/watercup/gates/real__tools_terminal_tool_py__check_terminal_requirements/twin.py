"""twin for tools/terminal_tool.py:check_terminal_requirements."""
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
    PY_MODULE = "tools/terminal_tool.py"
    PY_FN = "check_terminal_requirements"
    C_FN = "check_terminal_requirements"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {}
        if hasattr(mod, "_get_env_config"):
            saved["_get_env_config"] = getattr(mod, "_get_env_config")
        if hasattr(mod, "_REQUIREMENT_CHECKERS"):
            saved["_REQUIREMENT_CHECKERS"] = getattr(mod, "_REQUIREMENT_CHECKERS")
        try:
            if "_get_env_config" in saved:
                mod._get_env_config = lambda: {"env_type": "local"}
            if "_REQUIREMENT_CHECKERS" in saved:
                mod._REQUIREMENT_CHECKERS = {"local": lambda cfg: True}
            return str(self._fn())
        finally:
            for _n, _v in saved.items():
                setattr(mod, _n, _v)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
