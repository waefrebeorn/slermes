"""twin for agent/credential_pool.py:__getattr__."""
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
    PY_FN = "__getattr__"
    C_FN = "__getattr__"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        entry = self._mod.PooledCredential(provider="testprov", id="e1", label="e1", auth_type="api_key", priority=0, source="manual", access_token="tok", extra=fx.get("extra") or {})
        try:
            return str(entry.__getattr__(fx.get("attr") or "scope"))
        except AttributeError:
            return "raise:AttributeError"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
