"""twin for gateway/platforms/base.py:_profile_cache_roots."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/base.py"
    PY_FN = "_profile_cache_roots"
    C_FN = "gw_profile_roots_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_dirs = mod._profile_dirs
        saved_home = mod.get_hermes_home
        try:
            mod._profile_dirs = lambda: [Path(p) for p in (fx.get("profiles") or [])]
            mod.get_hermes_home = lambda: Path(fx.get("home") or "")
            r = self._fn()
            return ";".join(str(p).replace("\\", "/") for p in r)
        finally:
            mod._profile_dirs = saved_dirs
            mod.get_hermes_home = saved_home

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
