"""twin for hermes_cli/tools_config.py:_xai_credentials_present."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/tools_config.py"
    PY_FN = "_xai_credentials_present"
    C_FN = "_xai_credentials_present"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub_auth = types.ModuleType("hermes_cli.auth")
        def _boom():
            raise RuntimeError("no tokens")
        stub_auth._read_xai_oauth_tokens = _boom
        stub_scope = types.ModuleType("agent.secret_scope")
        stub_scope.get_secret = lambda name, default="": ""
        saved_auth = sys.modules.get("hermes_cli.auth")
        saved_scope = sys.modules.get("agent.secret_scope")
        saved_env = getattr(mod, "get_env_value", None)
        try:
            sys.modules["hermes_cli.auth"] = stub_auth
            sys.modules["agent.secret_scope"] = stub_scope
            if saved_env is not None:
                mod.get_env_value = lambda var: ""
            return str(self._fn())
        finally:
            if saved_auth is None:
                sys.modules.pop("hermes_cli.auth", None)
            else:
                sys.modules["hermes_cli.auth"] = saved_auth
            if saved_scope is None:
                sys.modules.pop("agent.secret_scope", None)
            else:
                sys.modules["agent.secret_scope"] = saved_scope
            if saved_env is not None:
                mod.get_env_value = saved_env

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
