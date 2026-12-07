"""twin for hermes_cli/auth.py:_resolve_api_key_provider_secret."""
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
    PY_FN = "_resolve_api_key_provider_secret"
    C_FN = "_resolve_api_key_provider_secret"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        cfg_stub = types.ModuleType("hermes_cli.config")
        cfg_stub.get_env_value_prefer_dotenv = lambda k: fx.get("env_value") or "sk-test-1"
        saved_cfg = sys.modules.get("hermes_cli.config")
        saved_prof = getattr(mod, "_credential_profile", None)
        saved_keyenv = getattr(mod, "_model_level_key_env", None)
        pconfig = types.SimpleNamespace(api_key_env_vars=["OPENAI_API_KEY"])
        try:
            sys.modules["hermes_cli.config"] = cfg_stub
            if saved_prof is not None:
                mod._credential_profile = lambda pid: None
            if saved_keyenv is not None:
                mod._model_level_key_env = lambda pid: None
            r = self._fn(fx.get("provider_id") or "openai", pconfig)
            return "|".join(str(x) for x in r) if isinstance(r, tuple) else str(r)
        finally:
            if saved_cfg is None:
                sys.modules.pop("hermes_cli.config", None)
            else:
                sys.modules["hermes_cli.config"] = saved_cfg
            if saved_prof is not None:
                mod._credential_profile = saved_prof
            if saved_keyenv is not None:
                mod._model_level_key_env = saved_keyenv

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
