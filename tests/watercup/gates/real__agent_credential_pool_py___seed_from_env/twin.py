"""twin for agent/credential_pool.py:_seed_from_env."""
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
    PY_FN = "_seed_from_env"
    C_FN = "_seed_from_env"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_seed = getattr(mod, "_profile_seeds_pool", None)
        try:
            if saved_seed is not None:
                mod._profile_seeds_pool = lambda provider: False
            changed, active = self._fn(fx.get("provider") or "unknownprov", [])
            return "%s|%d" % (changed, len(active))
        finally:
            if saved_seed is not None:
                mod._profile_seeds_pool = saved_seed

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
