"""twin for agent/credential_pool.py:_sync_device_code_entry_to_auth_store."""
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
    PY_FN = "_sync_device_code_entry_to_auth_store"
    C_FN = "_sync_device_code_entry_to_auth_store"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        def _entry(spec):
            return self._mod.PooledCredential(provider=fx.get("provider") or "testprov", id=spec.get("id"), label=spec.get("label") or spec.get("id") or "", auth_type=spec.get("auth_type") or "api_key", priority=int(spec.get("priority") or 0), source=spec.get("source") or "manual", access_token=spec.get("access_token") or "tok", refresh_token=spec.get("refresh_token"), extra=spec.get("extra") or {})
        pool = self._mod.CredentialPool(fx.get("provider") or "testprov", [_entry(e) for e in (fx.get("entries") or [])])
        mod = self._mod
        entry = pool._entries[0]
        saved_src = getattr(mod, "_load_provider_state_with_source", None)
        saved_save = getattr(mod, "_save_provider_state", None)
        saved_store = getattr(mod, "_store_provider_state", None)
        try:
            if saved_src is not None:
                mod._load_provider_state_with_source = lambda store, pid: (None, "profile")
            if saved_save is not None:
                mod._save_provider_state = lambda *a, **kw: None
            if saved_store is not None:
                mod._store_provider_state = lambda *a, **kw: None
            pool._sync_device_code_entry_to_auth_store(entry)
            return "done"
        finally:
            if saved_src is not None:
                mod._load_provider_state_with_source = saved_src
            if saved_save is not None:
                mod._save_provider_state = saved_save
            if saved_store is not None:
                mod._store_provider_state = saved_store

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
