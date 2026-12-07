"""twin for agent/credential_pool.py:_normalize_pool_priorities."""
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
    PY_FN = "_normalize_pool_priorities"
    C_FN = "_normalize_pool_priorities"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        entries = [self._mod.PooledCredential(provider="anthropic", id=e.get("id"), label=e.get("label") or "", auth_type="api_key", priority=int(e.get("priority") or 0), source=e.get("source") or "", access_token="tok") for e in (fx.get("entries") or [])]
        changed = self._fn(fx.get("provider") or "anthropic", entries)
        return "%s|%s" % (changed, ",".join(str(e.priority) for e in entries))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
