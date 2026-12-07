"""twin for agent/models_dev.py:list_provider_models."""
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
    PY_FN = "list_provider_models"
    C_FN = "list_provider_models"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_gpm = getattr(mod, "_get_provider_models", None)
        try:
            if saved_gpm is not None:
                mod._get_provider_models = lambda provider, allow_network=True, config=None: None
            r = self._fn(fx.get("provider") or "nope")
            return "count:%d" % len(r) if isinstance(r, list) else str(r)
        finally:
            if saved_gpm is not None:
                mod._get_provider_models = saved_gpm

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
