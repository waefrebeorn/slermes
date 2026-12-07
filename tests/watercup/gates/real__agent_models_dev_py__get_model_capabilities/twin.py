"""twin for agent/models_dev.py:get_model_capabilities."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/models_dev.py"
    PY_FN = "get_model_capabilities"
    C_FN = "get_model_capabilities"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_gpm = getattr(mod, "_get_provider_models", None)
        try:
            if saved_gpm is not None:
                mod._get_provider_models = lambda provider, allow_network=False, config=None: None
            r = self._fn(fx.get("provider") or "p1", fx.get("model") or "m1")
            return "None" if r is None else type(r).__name__
        finally:
            if saved_gpm is not None:
                mod._get_provider_models = saved_gpm

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
