"""twin for agent/credential_pool.py:_persist."""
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
    PY_FN = "_persist"
    C_FN = "_persist"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        def _entry(spec):
            return self._mod.PooledCredential(provider=fx.get("provider") or "testprov", id=spec.get("id"), label=spec.get("label") or spec.get("id") or "", auth_type=spec.get("auth_type") or "api_key", priority=int(spec.get("priority") or 0), source=spec.get("source") or "manual", access_token=spec.get("access_token") or "tok", refresh_token=spec.get("refresh_token"), last_status=spec.get("last_status"), last_status_at=spec.get("last_status_at"), last_error_code=spec.get("last_error_code"), last_error_reset_at=spec.get("last_error_reset_at"), expires_at_ms=spec.get("expires_at_ms"))
        pool = self._mod.CredentialPool(fx.get("provider") or "testprov", [_entry(e) for e in (fx.get("entries") or [])])
        import contextlib as _cl
        mod = self._mod
        calls = []
        pool._store_synced = lambda: _cl.nullcontext()
        pool._adopt_written_rows = lambda written: calls.append(("adopted", len(written or [])))
        saved_pp = mod.persist_pool_entries
        try:
            mod.persist_pool_entries = lambda provider, rows, removed_ids=None, status_cleared_ids=None, token_bases=None: (rows, calls.append(("wrote", len(rows))))[0]
            pool._persist()
            return "%s|%s" % (calls[0][1] if calls else 0, calls[-1][0] if calls else "none")
        finally:
            mod.persist_pool_entries = saved_pp

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
