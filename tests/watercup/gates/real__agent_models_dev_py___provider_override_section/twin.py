"""twin for agent/models_dev.py:_provider_override_section."""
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
    PY_FN = "_provider_override_section"
    C_FN = "_provider_override_section"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_load = getattr(mod, "_load_model_overrides", None)
        try:
            if saved_load is not None:
                mod._load_model_overrides = lambda config=None: fx.get("overrides") or {"p1": {"m1": {}}}
            r = self._fn(fx.get("provider") or "p1")
            return "count:%d" % len(r) if isinstance(r, dict) else str(r)
        finally:
            if saved_load is not None:
                mod._load_model_overrides = saved_load

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
