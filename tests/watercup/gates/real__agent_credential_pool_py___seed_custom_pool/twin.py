"""twin for agent/credential_pool.py:_seed_custom_pool."""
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
    PY_FN = "_seed_custom_pool"
    C_FN = "_seed_custom_pool"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_cfg = mod._get_custom_provider_config
        saved_load = mod._load_config_safe
        entries = []
        try:
            mod._get_custom_provider_config = lambda pool_key: fx.get("cp_config")
            mod._load_config_safe = lambda: {}
            changed, active = self._fn(fx.get("pool_key") or "custom:cfg", entries)
            return "%s|%s" % (changed, ",".join(sorted(str(s) for s in active)))
        finally:
            mod._get_custom_provider_config = saved_cfg
            mod._load_config_safe = saved_load

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
