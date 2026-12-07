"""twin for hermes_cli/main.py:_has_any_provider_configured."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main.py"
    PY_FN = "_has_any_provider_configured"
    C_FN = "_has_any_provider_configured"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        cfg_stub = types.ModuleType("hermes_cli.config")
        cfg_stub.DEFAULT_CONFIG = {"model": "def-model"}
        cfg_stub.get_env_path = lambda: Path("/nonexistent/.env")
        cfg_stub.get_hermes_home = lambda: Path("/home/u/.hermes")
        cfg_stub.load_config = lambda: dict(fx.get("config") or {})
        cfg_stub.split_model_config_default = lambda v: (v, None)
        auth_stub = types.ModuleType("hermes_cli.auth")
        auth_stub.PROVIDER_REGISTRY = {}
        auth_stub.get_auth_status = lambda: dict(fx.get("auth_status") or {})
        auth_stub._load_auth_store = lambda: {}
        auth_stub._load_provider_state = lambda: {}
        saved_c = sys.modules.get("hermes_cli.config")
        saved_a = sys.modules.get("hermes_cli.auth")
        saved_dotenv = getattr(mod, "_dotenv_has_provider_key", None)
        import os as _os
        saved_env = _os.environ.get("OPENAI_API_KEY")
        try:
            sys.modules["hermes_cli.config"] = cfg_stub
            sys.modules["hermes_cli.auth"] = auth_stub
            if saved_dotenv is not None:
                mod._dotenv_has_provider_key = lambda p, vars_: False
            if fx.get("env_has_key"):
                _os.environ["OPENAI_API_KEY"] = "sk-test"
            else:
                _os.environ.pop("OPENAI_API_KEY", None)
            r = self._fn(strict_profile_scope=bool(fx.get("strict")))
            return "1" if r else "0"
        finally:
            if saved_c is None:
                sys.modules.pop("hermes_cli.config", None)
            else:
                sys.modules["hermes_cli.config"] = saved_c
            if saved_a is None:
                sys.modules.pop("hermes_cli.auth", None)
            else:
                sys.modules["hermes_cli.auth"] = saved_a
            if saved_dotenv is not None:
                mod._dotenv_has_provider_key = saved_dotenv
            if saved_env is None:
                _os.environ.pop("OPENAI_API_KEY", None)
            else:
                _os.environ["OPENAI_API_KEY"] = saved_env

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
