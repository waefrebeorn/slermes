"""twin for agent/models_dev.py:_get_provider_models."""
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
    PY_FN = "_get_provider_models"
    C_FN = "_get_provider_models"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_id = getattr(mod, "_models_dev_id", None)
        try:
            if saved_id is not None:
                mod._models_dev_id = lambda provider, config=None: None
            r = self._fn(fx.get("provider") or "nope-provider")
            return "None" if r is None else str(r)[:40]
        finally:
            if saved_id is not None:
                mod._models_dev_id = saved_id

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
