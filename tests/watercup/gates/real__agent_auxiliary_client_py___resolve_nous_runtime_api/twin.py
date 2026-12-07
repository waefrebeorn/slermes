"""twin for agent/auxiliary_client.py:_resolve_nous_runtime_api."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_resolve_nous_runtime_api"
    C_FN = "_resolve_nous_runtime_api"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_pool = getattr(mod, "_resolve_nous_pool_runtime_api", None)
        stub = types.ModuleType("hermes_cli.auth")
        stub.resolve_nous_runtime_credentials = lambda timeout_seconds=None, force_refresh=False, stale_access_token=None: {"api_key": fx.get("api_key") or "nk", "base_url": fx.get("base_url") or "https://nous.example"}
        saved_auth = sys.modules.get("hermes_cli.auth")
        try:
            if saved_pool is not None:
                mod._resolve_nous_pool_runtime_api = lambda force_refresh=False: None
            sys.modules["hermes_cli.auth"] = stub
            r = self._fn()
            return "None" if r is None else "%s|%s" % (r[0], r[1])
        finally:
            if saved_pool is not None:
                mod._resolve_nous_pool_runtime_api = saved_pool
            if saved_auth is None:
                sys.modules.pop("hermes_cli.auth", None)
            else:
                sys.modules["hermes_cli.auth"] = saved_auth

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
