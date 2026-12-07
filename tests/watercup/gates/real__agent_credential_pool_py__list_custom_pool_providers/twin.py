"""twin for agent/credential_pool.py:list_custom_pool_providers."""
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
    PY_FN = "list_custom_pool_providers"
    C_FN = "list_custom_pool_providers"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod.read_credential_pool
        try:
            mod.read_credential_pool = lambda provider: dict(fx.get("pool_data") or {})
            return ",".join(str(x) for x in self._fn())
        finally:
            mod.read_credential_pool = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
