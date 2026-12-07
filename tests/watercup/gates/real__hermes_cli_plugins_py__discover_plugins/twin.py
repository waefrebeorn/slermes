"""twin for hermes_cli/plugins.py:discover_plugins."""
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
    PY_FN = "discover_plugins"
    C_FN = "discover_plugins"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("agent.safe_worker_policy")
        stub.safe_worker_enabled = lambda: True
        saved_sw = sys.modules.get("agent.safe_worker_policy")
        try:
            sys.modules["agent.safe_worker_policy"] = stub
            r = self._fn()
            return "returned" if r is None else "value"
        finally:
            if saved_sw is None:
                sys.modules.pop("agent.safe_worker_policy", None)
            else:
                sys.modules["agent.safe_worker_policy"] = saved_sw

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
