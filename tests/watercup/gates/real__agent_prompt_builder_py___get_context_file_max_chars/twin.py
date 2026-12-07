"""twin for agent/prompt_builder.py:_get_context_file_max_chars."""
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
    PY_FN = "_get_context_file_max_chars"
    C_FN = "_get_context_file_max_chars"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_ro = getattr(mod, "_config_readonly", None)
        try:
            if saved_ro is not None:
                mod._config_readonly = lambda key: {}
            return str(self._fn(fx.get("context_length")))
        finally:
            if saved_ro is not None:
                mod._config_readonly = saved_ro


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
