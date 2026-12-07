"""twin for agent/models_dev.py:_default_model_override."""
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
    PY_FN = "_default_model_override"
    C_FN = "_default_model_override"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_sec = getattr(mod, "_provider_override_section", None)
        saved_load = getattr(mod, "_load_model_overrides", None)
        try:
            if saved_sec is not None:
                mod._provider_override_section = lambda provider, config=None: None
            if saved_load is not None:
                mod._load_model_overrides = lambda config=None: fx.get("overrides") or {"_default": {"context_window": 123}}
            r = self._fn(fx.get("provider") or "p1")
            return str(r.get("context_window")) if isinstance(r, dict) else str(r)
        finally:
            if saved_sec is not None:
                mod._provider_override_section = saved_sec
            if saved_load is not None:
                mod._load_model_overrides = saved_load

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
