"""twin for agent/auxiliary_client.py:_resolve_xai_oauth_for_aux."""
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
    PY_FN = "_resolve_xai_oauth_for_aux"
    C_FN = "_resolve_xai_oauth_for_aux"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = types.ModuleType("hermes_cli.auth")
        stub.DEFAULT_XAI_OAUTH_BASE_URL = "https://xai.example"
        stub._xai_validate_inference_base_url = lambda v: v
        saved_auth = sys.modules.get("hermes_cli.auth")
        saved_load_pool = getattr(mod, "load_pool", None)
        try:
            sys.modules["hermes_cli.auth"] = stub
            if saved_load_pool is not None:
                mod.load_pool = lambda provider: types.SimpleNamespace(has_credentials=lambda: False)
            r = self._fn(fx.get("model"))
            return "None" if r is None else "%s|%s" % (r[0], r[1])
        finally:
            if saved_auth is None:
                sys.modules.pop("hermes_cli.auth", None)
            else:
                sys.modules["hermes_cli.auth"] = saved_auth
            if saved_load_pool is not None:
                mod.load_pool = saved_load_pool

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
