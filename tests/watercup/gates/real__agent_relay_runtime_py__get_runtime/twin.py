"""twin for agent/relay_runtime.py:get_runtime."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/relay_runtime.py"
    PY_FN = "get_runtime"
    C_FN = "get_runtime"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_reg = getattr(mod, "HOST_REGISTRY", None)
        try:
            if saved_reg is not None:
                mod.HOST_REGISTRY = types.SimpleNamespace(for_profile=lambda key, create=True: None)
            r = self._fn(create=False)
            return "None" if r is None else "host"
        finally:
            if saved_reg is not None:
                mod.HOST_REGISTRY = saved_reg

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
