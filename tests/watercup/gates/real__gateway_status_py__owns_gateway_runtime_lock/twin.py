"""twin for gateway/status.py:owns_gateway_runtime_lock."""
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
    PY_FN = "owns_gateway_runtime_lock"
    C_FN = "owns_gateway_runtime_lock"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = types.ModuleType("gateway.runtime_ownership")
        stub.process_ownership = types.SimpleNamespace(owns=lambda home: bool(fx.get("owns")))
        saved_mod = sys.modules.get("gateway.runtime_ownership")
        saved_home = mod._get_process_hermes_home
        try:
            sys.modules["gateway.runtime_ownership"] = stub
            mod._get_process_hermes_home = lambda: Path("/home/u/.hermes")
            return "1" if self._fn() else "0"
        finally:
            if saved_mod is None:
                sys.modules.pop("gateway.runtime_ownership", None)
            else:
                sys.modules["gateway.runtime_ownership"] = saved_mod
            mod._get_process_hermes_home = saved_home

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
