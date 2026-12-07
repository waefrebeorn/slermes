"""twin for agent/credential_pool.py:runtime_api_key."""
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
    PY_FN = "runtime_api_key"
    C_FN = "runtime_api_key"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        entry = self._mod.PooledCredential(provider=fx.get("provider") or "testprov", id="e1", label="e1", auth_type="api_key", priority=0, source="manual", access_token=fx.get("access_token") or "tok")
        return str(entry.runtime_api_key)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
