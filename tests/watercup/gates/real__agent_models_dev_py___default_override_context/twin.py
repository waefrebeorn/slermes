"""twin for agent/models_dev.py:_default_override_context."""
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
    PY_FN = "_default_override_context"
    C_FN = "_default_override_context"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_def = getattr(mod, "_default_model_override", None)
        try:
            if saved_def is not None:
                mod._default_model_override = lambda provider: fx.get("default") or {"context_window": 999}
            return str(self._fn(fx.get("provider") or "p1"))
        finally:
            if saved_def is not None:
                mod._default_model_override = saved_def

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
