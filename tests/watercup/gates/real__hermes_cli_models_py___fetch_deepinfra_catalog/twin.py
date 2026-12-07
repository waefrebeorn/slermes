"""twin for hermes_cli/models.py:_fetch_deepinfra_catalog."""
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
    PY_FN = "_fetch_deepinfra_catalog"
    C_FN = "_fetch_deepinfra_catalog"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import time as _time
        saved_url = getattr(mod, "_deepinfra_catalog_url", None)
        saved_neg = getattr(mod, "_deepinfra_catalog_neg_cache", None)
        saved_cache = getattr(mod, "_deepinfra_catalog_cache", None)
        try:
            if saved_url is not None:
                mod._deepinfra_catalog_url = lambda: ("k1", "https://x.example/models")
            if saved_neg is not None:
                saved_neg.clear()
                saved_neg["k1"] = _time.monotonic()
            if saved_cache is not None:
                saved_cache.pop("k1", None)
            r = self._fn()
            return "None" if r is None else str(r)
        finally:
            if saved_url is not None:
                mod._deepinfra_catalog_url = saved_url
            if saved_neg is not None:
                saved_neg.pop("k1", None)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
