"""twin for agent/credential_pool.py:_keyed_custom_pool_matches."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/credential_pool.py"
    PY_FN = "_keyed_custom_pool_matches"
    C_FN = "_keyed_custom_pool_matches"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_iter = mod._iter_custom_providers
        try:
            mod._iter_custom_providers = lambda config=None: iter(fx.get("providers") or [])
            return str(self._fn(fx.get("pool_provider") or "", fx.get("provider_norm") or "", fx.get("base_url")))
        finally:
            mod._iter_custom_providers = saved_iter

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
