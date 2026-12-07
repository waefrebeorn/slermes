"""twin for agent/credential_pool.py:mark_exhausted_and_rotate."""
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
    PY_FN = "mark_exhausted_and_rotate"
    C_FN = "mark_exhausted_and_rotate"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        def _entry(spec):
            return self._mod.PooledCredential(provider=fx.get("provider") or "testprov", id=spec.get("id"), label=spec.get("label") or spec.get("id") or "", auth_type=spec.get("auth_type") or "api_key", priority=int(spec.get("priority") or 0), source=spec.get("source") or "manual", access_token=spec.get("access_token") or "tok", last_status=spec.get("last_status"), last_status_at=spec.get("last_status_at"), last_error_code=spec.get("last_error_code"), last_error_reset_at=spec.get("last_error_reset_at"), expires_at_ms=spec.get("expires_at_ms"))
        pool = self._mod.CredentialPool(fx.get("provider") or "testprov", [_entry(e) for e in (fx.get("entries") or [])])
        pool._current_id = "e1"
        pool._persist = lambda *a, **kw: None
        r = pool.mark_exhausted_and_rotate(status_code=429, credential_id="e1")
        return str(r.id) if r is not None else "None"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
