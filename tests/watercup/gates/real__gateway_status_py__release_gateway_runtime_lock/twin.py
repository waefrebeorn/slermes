"""twin for gateway/status.py:release_gateway_runtime_lock."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/status.py"
    PY_FN = "release_gateway_runtime_lock"
    C_FN = "release_gateway_runtime_lock"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = types.ModuleType("gateway.runtime_ownership")
        calls = []
        stub.process_ownership = types.SimpleNamespace(close=lambda: calls.append("closed"))
        saved_mod = sys.modules.get("gateway.runtime_ownership")
        saved_clear = mod._clear_running_pid_cache
        try:
            sys.modules["gateway.runtime_ownership"] = stub
            mod._clear_running_pid_cache = lambda: calls.append("cleared")
            self._fn()
            return "|".join(calls)
        finally:
            if saved_mod is None:
                sys.modules.pop("gateway.runtime_ownership", None)
            else:
                sys.modules["gateway.runtime_ownership"] = saved_mod
            mod._clear_running_pid_cache = saved_clear

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
