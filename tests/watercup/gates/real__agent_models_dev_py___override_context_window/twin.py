"""twin for agent/models_dev.py:_override_context_window."""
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
    PY_FN = "_override_context_window"
    C_FN = "_override_context_window"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_expl = getattr(mod, "_explicit_model_override", None)
        try:
            if saved_expl is not None:
                mod._explicit_model_override = lambda provider, model, config=None: fx.get("override") or {"context_window": 777}
            return str(self._fn(fx.get("provider") or "p1", fx.get("model") or "m1"))
        finally:
            if saved_expl is not None:
                mod._explicit_model_override = saved_expl

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
