"""twin for agent/credential_pool.py:load_pool."""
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
    PY_FN = "load_pool"
    C_FN = "load_pool"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_read = mod.read_credential_pool
        saved_sing = mod._seed_from_singletons
        saved_env = mod._seed_from_env
        saved_load = mod._load_auth_store
        try:
            mod.read_credential_pool = lambda provider: [dict(p) for p in (fx.get("raw_entries") or [])]
            mod._seed_from_singletons = lambda provider, entries: (False, set())
            mod._seed_from_env = lambda provider, entries: (False, set())
            mod._load_auth_store = lambda: {}
            pool = self._fn(fx.get("provider") or "testprov")
            return ",".join(e.id for e in pool.entries())
        finally:
            mod.read_credential_pool = saved_read
            mod._seed_from_singletons = saved_sing
            mod._seed_from_env = saved_env
            mod._load_auth_store = saved_load

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
