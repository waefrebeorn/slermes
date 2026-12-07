"""twin for agent/credential_pool.py:_get_custom_provider_config."""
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
    PY_FN = "_get_custom_provider_config"
    C_FN = "_get_custom_provider_config"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_iter = mod._iter_custom_providers
        try:
            mod._iter_custom_providers = lambda config=None: iter(fx.get("providers") or [])
            r = self._fn(fx.get("pool_key") or "")
            return "None" if r is None else str((r or {}).get("name"))
        finally:
            mod._iter_custom_providers = saved_iter

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
