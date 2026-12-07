"""twin for hermes_cli/models.py:get_cached_nous_free_tier."""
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
    PY_FN = "get_cached_nous_free_tier"
    C_FN = "get_cached_nous_free_tier"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_key = getattr(mod, "_pricing_profile_key", None)
        saved_cache = getattr(mod, "_free_tier_cache", None)
        saved_snapshot = dict(saved_cache) if isinstance(saved_cache, dict) else None
        try:
            if saved_key is not None:
                mod._pricing_profile_key = lambda: "prof"
            if isinstance(saved_cache, dict):
                saved_cache.pop("prof", None)
            r = self._fn()
            return "None" if r is None else str(r)
        finally:
            if saved_key is not None:
                mod._pricing_profile_key = saved_key
            if isinstance(saved_cache, dict) and saved_snapshot is not None:
                saved_cache.clear()
                saved_cache.update(saved_snapshot)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
