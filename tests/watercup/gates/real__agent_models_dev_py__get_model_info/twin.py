"""twin for agent/models_dev.py:get_model_info."""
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
    PY_FN = "get_model_info"
    C_FN = "get_model_info"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_mid = getattr(mod, "_models_dev_id", None)
        saved_reg = getattr(mod, "_registry_models", None)
        try:
            if saved_mid is not None:
                mod._models_dev_id = lambda provider, config=None: "openai"
            if saved_reg is not None:
                mod._registry_models = lambda mdev_id, allow_network=False: None
            r = self._fn(fx.get("provider_id") or "openai", fx.get("model_id") or "m1")
            return "None" if r is None else type(r).__name__
        finally:
            if saved_mid is not None:
                mod._models_dev_id = saved_mid
            if saved_reg is not None:
                mod._registry_models = saved_reg

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
