"""twin for agent/models_dev.py:_load_model_overrides."""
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
    PY_FN = "_load_model_overrides"
    C_FN = "_load_model_overrides"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_cfg = getattr(mod, "_cfg_get", None)
        try:
            if saved_cfg is not None:
                mod._cfg_get = lambda *a, **kw: fx.get("overrides") or {"a": 1}
            r = self._fn()
            return ",".join(sorted(r.keys())) if isinstance(r, dict) else str(r)
        finally:
            if saved_cfg is not None:
                mod._cfg_get = saved_cfg

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
