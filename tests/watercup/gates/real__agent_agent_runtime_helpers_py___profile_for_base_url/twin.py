"""twin for agent/agent_runtime_helpers.py:_profile_for_base_url."""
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
    PY_FN = "_profile_for_base_url"
    C_FN = "_profile_for_base_url"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("providers")
        stub.list_providers = lambda: [types.SimpleNamespace(hidden=False, base_url="https://api.example", name="prof")]
        saved_prov = sys.modules.get("providers")
        try:
            if saved_prov is not None:
                _saved_list = getattr(saved_prov, "list_providers", None)
                saved_prov.list_providers = stub.list_providers
            else:
                sys.modules["providers"] = stub
                _saved_list = None
            r = self._fn(fx.get("base_url") or "https://api.example/v1")
            return str(getattr(r, "name", r)) if r is not None else "None"
        finally:
            if saved_prov is None:
                sys.modules.pop("providers", None)
            elif _saved_list is not None:
                saved_prov.list_providers = _saved_list

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
