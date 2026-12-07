"""twin for agent/prompt_builder.py:build_environment_hints."""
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
    PY_FN = "build_environment_hints"
    C_FN = "build_environment_hints"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_tenv_read", None)
        try:
            if saved is not None:
                mod._tenv_read = lambda name, default="": "local" if name == "TERMINAL_ENV" else default
            r = self._fn()
            return "nonempty" if r else "empty"
        finally:
            if saved is not None:
                mod._tenv_read = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
