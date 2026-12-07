"""twin for agent/credential_pool.py:_claude_code_credentials_lock."""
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
    PY_FN = "_claude_code_credentials_lock"
    C_FN = "_claude_code_credentials_lock"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        def _entry(spec):
            return self._mod.PooledCredential(provider=fx.get("provider") or "testprov", id=spec.get("id"), label=spec.get("label") or spec.get("id") or "", auth_type=spec.get("auth_type") or "api_key", priority=int(spec.get("priority") or 0), source=spec.get("source") or "manual", access_token=spec.get("access_token") or "tok", refresh_token=spec.get("refresh_token"), last_status=spec.get("last_status"), last_status_at=spec.get("last_status_at"))
        pool = self._mod.CredentialPool(fx.get("provider") or "testprov", [_entry(e) for e in (fx.get("entries") or [])])
        mod = self._mod
        stub = types.ModuleType("agent.anthropic_credentials")
        stub.claude_code_credentials_path = lambda: Path("/cc/creds.json")
        sentinel = object()
        calls = []
        saved_lock = mod._auth_store_lock
        saved_ac = sys.modules.get("agent.anthropic_credentials")
        try:
            sys.modules["agent.anthropic_credentials"] = stub
            mod._auth_store_lock = lambda timeout_seconds=None, target_path=None: calls.append(target_path) or sentinel
            r = pool._claude_code_credentials_lock()
            return "locked" if r is sentinel and calls and str(calls[0]).endswith("creds.json") else "other"
        finally:
            mod._auth_store_lock = saved_lock
            if saved_ac is None:
                sys.modules.pop("agent.anthropic_credentials", None)
            else:
                sys.modules["agent.anthropic_credentials"] = saved_ac

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
