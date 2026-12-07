"""twin for agent/credential_pool.py:_singleton_target_for_entry."""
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
    PY_FN = "_singleton_target_for_entry"
    C_FN = "_singleton_target_for_entry"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        def _entry(spec):
            return self._mod.PooledCredential(provider=fx.get("provider") or "testprov", id=spec.get("id"), label=spec.get("label") or spec.get("id") or "", auth_type=spec.get("auth_type") or "api_key", priority=int(spec.get("priority") or 0), source=spec.get("source") or "manual", access_token=spec.get("access_token") or "tok", refresh_token=spec.get("refresh_token"), extra=spec.get("extra") or {})
        pool = self._mod.CredentialPool(fx.get("provider") or "testprov", [_entry(e) for e in (fx.get("entries") or [])])
        pool._borrowed_root_ids = set(fx.get("borrowed_ids") or [])
        stub = types.ModuleType("agent.anthropic_credentials")
        stub._root_hermes_oauth_file = lambda: Path("/root/.anthropic_oauth.json")
        saved_ac = sys.modules.get("agent.anthropic_credentials")
        try:
            sys.modules["agent.anthropic_credentials"] = stub
            entry = pool._entries[0]
            r = self._fn(pool, entry)
            return "None" if r is None else str(r).replace("\\", "/")
        finally:
            if saved_ac is None:
                sys.modules.pop("agent.anthropic_credentials", None)
            else:
                sys.modules["agent.anthropic_credentials"] = saved_ac

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
