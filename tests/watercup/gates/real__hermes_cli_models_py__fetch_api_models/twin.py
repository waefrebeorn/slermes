"""twin for hermes_cli/models.py:fetch_api_models."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "fetch_api_models"
    C_FN = "fetch_api_models"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "probe_api_models", None)
        try:
            if saved is not None:
                mod.probe_api_models = lambda *a, **kw: fx.get("probe") or {"models": ["m1"]}
            r = self._fn(fx.get("api_key") or "k", fx.get("base_url") or "https://x.example")
            return ",".join(str(x) for x in r) if isinstance(r, list) else str(r)
        finally:
            if saved is not None:
                mod.probe_api_models = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
