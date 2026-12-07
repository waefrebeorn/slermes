"""twin for tools/registry.py:_bound_json_error_result."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/registry.py"
    PY_FN = "_bound_json_error_result"
    C_FN = "_bound_json_error_result"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_max = getattr(mod, "_MAX_TOOL_ERROR_CHARS", None)
        saved_bound = getattr(mod, "_bound_error_text", None)
        try:
            if saved_max is not None:
                mod._MAX_TOOL_ERROR_CHARS = 10
            if saved_bound is not None:
                mod._bound_error_text = lambda s: s[:5]
            return str(self._fn(fx.get("result") or ""))
        finally:
            if saved_max is not None:
                mod._MAX_TOOL_ERROR_CHARS = saved_max
            if saved_bound is not None:
                mod._bound_error_text = saved_bound

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
