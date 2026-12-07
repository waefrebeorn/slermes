"""twin for hermes_cli/models.py:fetch_nous_recommended_models."""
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
    PY_FN = "fetch_nous_recommended_models"
    C_FN = "fetch_nous_recommended_models"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_cache = getattr(mod, "_nous_recommended_cache", None)
        saved_key = getattr(mod, "_pricing_profile_key", None)
        import time as _time
        try:
            if saved_key is not None:
                mod._pricing_profile_key = lambda: "prof"
            if saved_cache is not None:
                saved_cache.clear()
                saved_cache[("prof", "https://portal.nousresearch.com")] = ({"free": ["m1"]}, _time.monotonic())
            r = self._fn()
            return "keys:%d" % len(r) if isinstance(r, dict) else str(type(r).__name__)
        finally:
            if saved_cache is not None:
                saved_cache.clear()
            if saved_key is not None:
                mod._pricing_profile_key = saved_key

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
