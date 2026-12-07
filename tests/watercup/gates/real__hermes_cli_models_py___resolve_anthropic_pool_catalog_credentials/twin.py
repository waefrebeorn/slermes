"""twin for hermes_cli/models.py:_resolve_anthropic_pool_catalog_credentials."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "_resolve_anthropic_pool_catalog_credentials"
    C_FN = "_resolve_anthropic_pool_catalog_credentials"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cp_stub = types.ModuleType("agent.credential_pool")
        cp_stub.AUTH_TYPE_API_KEY = "api_key"
        auth_stub = types.ModuleType("hermes_cli.auth")
        auth_stub.read_credential_pool = lambda pid: fx.get("pool") or [{"auth_type": "api_key", "access_token": "tok1"}]
        saved_cp = sys.modules.get("agent.credential_pool")
        saved_auth = sys.modules.get("hermes_cli.auth")
        try:
            sys.modules["agent.credential_pool"] = cp_stub
            sys.modules["hermes_cli.auth"] = auth_stub
            r = self._fn()
            return "|".join(str(x) for x in r) if isinstance(r, tuple) else str(r)
        finally:
            if saved_cp is None:
                sys.modules.pop("agent.credential_pool", None)
            else:
                sys.modules["agent.credential_pool"] = saved_cp
            if saved_auth is None:
                sys.modules.pop("hermes_cli.auth", None)
            else:
                sys.modules["hermes_cli.auth"] = saved_auth

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
