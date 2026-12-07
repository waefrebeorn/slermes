"""twin for hermes_cli/auth.py:resolve_api_key_provider_credentials."""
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
    PY_FN = "resolve_api_key_provider_credentials"
    C_FN = "resolve_api_key_provider_credentials"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        pconfig = types.SimpleNamespace(auth_type="api_key", inference_base_url="https://api.example", id="deepseek")
        saved = {k: getattr(mod, k, None) for k in ("_registry_lookup", "_resolve_api_key_provider_secret", "provider_env_base_url", "_credential_profile", "default_api_key_base_url")}
        try:
            if saved.get("_registry_lookup") is not None:
                mod._registry_lookup = lambda pid: pconfig
            if saved.get("_resolve_api_key_provider_secret") is not None:
                mod._resolve_api_key_provider_secret = lambda pid, pc: ("sk-test-1", "env")
            if saved.get("provider_env_base_url") is not None:
                mod.provider_env_base_url = lambda pc: None
            if saved.get("_credential_profile") is not None:
                mod._credential_profile = lambda pid: None
            if saved.get("default_api_key_base_url") is not None:
                mod.default_api_key_base_url = lambda key, default, env_url=None: default
            r = self._fn("deepseek")
            return "|".join(str(r.get(k)) for k in ("provider", "api_key", "base_url", "source")) if isinstance(r, dict) else str(r)
        finally:
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
