"""twin for agent/models_dev.py:_override_for."""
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
    PY_FN = "_override_for"
    C_FN = "_override_for"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_expl = getattr(mod, "_explicit_model_override", None)
        saved_def = getattr(mod, "_default_model_override", None)
        try:
            if saved_expl is not None:
                mod._explicit_model_override = lambda provider, model, config=None: None
            if saved_def is not None:
                mod._default_model_override = lambda provider, config=None: fx.get("default") or {"context_window": 5}
            r = self._fn(fx.get("provider") or "p1", fx.get("model") or "m1", catalog_hit=False)
            return str(r.get("context_window")) if isinstance(r, dict) else str(r)
        finally:
            if saved_expl is not None:
                mod._explicit_model_override = saved_expl
            if saved_def is not None:
                mod._default_model_override = saved_def

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
