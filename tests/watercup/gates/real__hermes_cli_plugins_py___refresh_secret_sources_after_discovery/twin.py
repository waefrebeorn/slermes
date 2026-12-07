"""twin for hermes_cli/plugins.py:_refresh_secret_sources_after_discovery."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins.py"
    PY_FN = "_refresh_secret_sources_after_discovery"
    C_FN = "_refresh_secret_sources_after_discovery"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_refresh_secret_sources_after_discovery" in vars(_v):
                owner_cls = _v
                break
        reg_stub = types.ModuleType("agent.secret_sources.registry")
        reg_stub.list_plugin_sources = lambda: []
        env_stub = types.ModuleType("hermes_cli.env_loader")
        env_stub.load_hermes_dotenv = lambda *a, **kw: None
        env_stub.reset_secret_source_cache = lambda: None
        saved_reg = sys.modules.get("agent.secret_sources.registry")
        saved_env = sys.modules.get("hermes_cli.env_loader")
        obj = object.__new__(owner_cls)
        obj._plugin_secret_sources_reconciled = False
        try:
            sys.modules["agent.secret_sources.registry"] = reg_stub
            sys.modules["hermes_cli.env_loader"] = env_stub
            r = obj._refresh_secret_sources_after_discovery()
            return "returned" if r is None else "value"
        finally:
            if saved_reg is None:
                sys.modules.pop("agent.secret_sources.registry", None)
            else:
                sys.modules["agent.secret_sources.registry"] = saved_reg
            if saved_env is None:
                sys.modules.pop("hermes_cli.env_loader", None)
            else:
                sys.modules["hermes_cli.env_loader"] = saved_env

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
