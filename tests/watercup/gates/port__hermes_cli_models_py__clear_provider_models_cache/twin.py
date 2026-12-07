"""twin for hermes_cli/models.py:clear_provider_models_cache."""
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
    PY_FN = "clear_provider_models_cache"
    C_FN = "clear_provider_models_cache"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = types.ModuleType("hermes_cli.model_catalog")
        calls = []
        stub.clear_fetch_backoff = lambda *a, **kw: calls.append(1)
        saved_mc = sys.modules.get("hermes_cli.model_catalog")
        cache_attrs = [n for n in dir(mod) if n.endswith("_CACHE") or "cache" in n.lower()]
        try:
            sys.modules["hermes_cli.model_catalog"] = stub
            self._fn(fx.get("provider"))
            return "cleared" if calls else "silent"
        finally:
            if saved_mc is None:
                sys.modules.pop("hermes_cli.model_catalog", None)
            else:
                sys.modules["hermes_cli.model_catalog"] = saved_mc

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
