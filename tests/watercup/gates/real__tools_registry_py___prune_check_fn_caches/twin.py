"""twin for tools/registry.py:_prune_check_fn_caches."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/registry.py"
    PY_FN = "_prune_check_fn_caches"
    C_FN = "_prune_check_fn_caches"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = (dict(getattr(mod, "_check_fn_cache", {}) or {}), dict(getattr(mod, "_check_fn_last_good", {}) or {}))
        try:
            if hasattr(mod, "_check_fn_cache"):
                mod._check_fn_cache.clear()
                mod._check_fn_cache[("k", None)] = (0.0, True)
            if hasattr(mod, "_check_fn_last_good"):
                mod._check_fn_last_good.clear()
            self._fn(float(fx.get("now") or 100000.0))
            return "size:%d" % (len(mod._check_fn_cache) if hasattr(mod, "_check_fn_cache") else -1)
        finally:
            if hasattr(mod, "_check_fn_cache"):
                mod._check_fn_cache.clear()
                mod._check_fn_cache.update(saved[0])
            if hasattr(mod, "_check_fn_last_good"):
                mod._check_fn_last_good.clear()
                mod._check_fn_last_good.update(saved[1])

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
