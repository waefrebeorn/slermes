"""twin for agent/credential_pool.py:_fail_closed_unpersisted_rotation."""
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
    PY_FN = "_fail_closed_unpersisted_rotation"
    C_FN = "_fail_closed_unpersisted_rotation"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        def _entry(spec):
            return self._mod.PooledCredential(provider=fx.get("provider") or "testprov", id=spec.get("id"), label=spec.get("label") or spec.get("id") or "", auth_type=spec.get("auth_type") or "api_key", priority=int(spec.get("priority") or 0), source=spec.get("source") or "manual", access_token=spec.get("access_token") or "tok", refresh_token=spec.get("refresh_token"), last_status=spec.get("last_status"), last_status_at=spec.get("last_status_at"))
        pool = self._mod.CredentialPool(fx.get("provider") or "testprov", [_entry(e) for e in (fx.get("entries") or [])])
        calls = []
        pool._persist = lambda *a, **kw: calls.append("persist")
        saved_mark = type(pool)._mark_exhausted
        entry = pool._entries[0]
        try:
            pool._mark_exhausted = lambda e, code, ctx=None, **kw: calls.append("mark")
            pool._fail_closed_unpersisted_rotation(entry, RuntimeError("boom"), store="auth")
            return "marked" if "mark" in calls else "unmarked"
        finally:
            pool._mark_exhausted = saved_mark

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
