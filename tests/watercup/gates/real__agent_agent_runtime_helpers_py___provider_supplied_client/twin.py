"""twin for agent/agent_runtime_helpers.py:_provider_supplied_client."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/agent_runtime_helpers.py"
    PY_FN = "_provider_supplied_client"
    C_FN = "_provider_supplied_client"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("providers")
        saved_prov = sys.modules.get("providers")
        agent = types.SimpleNamespace(provider="")
        try:
            sys.modules["providers"] = stub
            r = self._fn(agent, {})
            return "None" if r is None else "value"
        finally:
            if saved_prov is None:
                sys.modules.pop("providers", None)
            else:
                sys.modules["providers"] = saved_prov

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
