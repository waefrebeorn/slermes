"""twin for agent/credential_pool.py:_prune_stale_seeded_entries."""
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
    PY_FN = "_prune_stale_seeded_entries"
    C_FN = "_prune_stale_seeded_entries"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        entries = [self._mod.PooledCredential(provider="testprov", id=e.get("id"), label=e.get("id") or "", auth_type="api_key", priority=0, source=e.get("source") or "", access_token="tok") for e in (fx.get("entries") or [])]
        changed = self._fn(entries, set(fx.get("active_sources") or []))
        return "%s|%s" % (changed, ",".join(e.id for e in entries))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
