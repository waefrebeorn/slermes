"""twin for agent/credential_pool.py:_seed_from_singletons."""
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
    PY_FN = "_seed_from_singletons"
    C_FN = "_seed_from_singletons"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_load = mod._load_auth_store
        try:
            mod._load_auth_store = lambda: {}
            changed, active = self._fn(fx.get("provider") or "unknownprov", [])
            return "%s|%d" % (changed, len(active))
        finally:
            mod._load_auth_store = saved_load

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
