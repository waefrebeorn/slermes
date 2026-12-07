"""twin for hermes_cli/auth.py:resolve_external_process_provider_credentials."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth.py"
    PY_FN = "resolve_external_process_provider_credentials"
    C_FN = "resolve_external_process_provider_credentials"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        pconfig = types.SimpleNamespace(auth_type="external_process", id="ext")
        pool_stub = types.ModuleType("agent.credential_pool_plugin")
        pool_stub.external_process_login = lambda pid, mode="peek": None
        saved_pool = sys.modules.get("agent.credential_pool_plugin")
        saved = {k: getattr(mod, k, None) for k in ("_registry_lookup", "_external_process_spec")}
        try:
            sys.modules["agent.credential_pool_plugin"] = pool_stub
            if saved.get("_registry_lookup") is not None:
                mod._registry_lookup = lambda pid: pconfig
            if saved.get("_external_process_spec") is not None:
                mod._external_process_spec = lambda pc: ("git", [], "https://x.example", "git", [])
            r = self._fn("ext")
            return "|".join(str(r.get(k)) for k in ("provider", "api_key", "base_url", "source")) if isinstance(r, dict) else str(r)
        finally:
            if saved_pool is None:
                sys.modules.pop("agent.credential_pool_plugin", None)
            else:
                sys.modules["agent.credential_pool_plugin"] = saved_pool
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
