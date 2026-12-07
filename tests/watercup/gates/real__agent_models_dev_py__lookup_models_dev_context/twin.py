"""twin for agent/models_dev.py:lookup_models_dev_context."""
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
    PY_FN = "lookup_models_dev_context"
    C_FN = "lookup_models_dev_context"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_ocw = getattr(mod, "_override_context_window", None)
        saved_caps = getattr(mod, "_provider_model_capabilities", None)
        try:
            if saved_ocw is not None:
                mod._override_context_window = lambda provider, model: None
            if saved_caps is not None:
                mod._provider_model_capabilities = lambda provider, model: fx.get("caps") or {"context_window": 4242}
            return str(self._fn(fx.get("provider") or "p1", fx.get("model") or "m1"))
        finally:
            if saved_ocw is not None:
                mod._override_context_window = saved_ocw
            if saved_caps is not None:
                mod._provider_model_capabilities = saved_caps

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
