"""twin for hermes_cli/plugins.py:has_middleware."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins.py"
    PY_FN = "has_middleware"
    C_FN = "has_middleware"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_dm = getattr(mod, "_delivery_manager", None)
        try:
            if saved_dm is not None:
                mod._delivery_manager = lambda: types.SimpleNamespace(_middleware=dict(fx.get("middleware") or {}))
            return str(self._fn(fx.get("kind") or "llm_call"))
        finally:
            if saved_dm is not None:
                mod._delivery_manager = saved_dm


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
