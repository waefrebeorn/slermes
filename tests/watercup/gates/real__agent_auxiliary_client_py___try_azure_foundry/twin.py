"""twin for agent/auxiliary_client.py:_try_azure_foundry."""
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
    PY_FN = "_try_azure_foundry"
    C_FN = "_try_azure_foundry"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        rp_stub = types.ModuleType("hermes_cli.runtime_provider")
        class _AuthError(Exception):
            pass
        def _boom(model_cfg):
            raise _AuthError("nope")
        rp_stub._resolve_azure_foundry_runtime = _boom
        auth_stub = types.ModuleType("hermes_cli.auth")
        auth_stub.AuthError = _AuthError
        cfg_stub = types.ModuleType("hermes_cli.config")
        cfg_stub.load_config_readonly = lambda: {"model": {}}
        saved_rp = sys.modules.get("hermes_cli.runtime_provider")
        saved_auth = sys.modules.get("hermes_cli.auth")
        saved_cfg = sys.modules.get("hermes_cli.config")
        try:
            sys.modules["hermes_cli.runtime_provider"] = rp_stub
            sys.modules["hermes_cli.auth"] = auth_stub
            sys.modules["hermes_cli.config"] = cfg_stub
            client, model = self._fn(model="m1")
            return "%s|%s" % (client, model)
        finally:
            for _name, _saved in (("hermes_cli.runtime_provider", saved_rp), ("hermes_cli.auth", saved_auth), ("hermes_cli.config", saved_cfg)):
                if _saved is None:
                    sys.modules.pop(_name, None)
                else:
                    sys.modules[_name] = _saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
