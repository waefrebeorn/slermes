"""twin for hermes_cli/plugins.py:start_background_plugin_discovery."""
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
    PY_FN = "start_background_plugin_discovery"
    C_FN = "start_background_plugin_discovery"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = types.ModuleType("agent.safe_worker_policy")
        stub.safe_worker_enabled = lambda: False
        saved_sw = sys.modules.get("agent.safe_worker_policy")
        saved_get = getattr(mod, "get_plugin_manager", None)
        try:
            sys.modules["agent.safe_worker_policy"] = stub
            if saved_get is not None:
                mod.get_plugin_manager = lambda: types.SimpleNamespace(_discovered=True)
            r = self._fn()
            return "returned" if r is None else "value"
        finally:
            if saved_sw is None:
                sys.modules.pop("agent.safe_worker_policy", None)
            else:
                sys.modules["agent.safe_worker_policy"] = saved_sw
            if saved_get is not None:
                mod.get_plugin_manager = saved_get

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
