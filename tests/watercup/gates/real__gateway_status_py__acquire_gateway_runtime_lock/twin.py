"""twin for gateway/status.py:acquire_gateway_runtime_lock."""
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
    PY_FN = "acquire_gateway_runtime_lock"
    C_FN = "acquire_gateway_runtime_lock"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = types.ModuleType("gateway.runtime_ownership")
        class _Conflict(Exception):
            pass
        stub.OwnershipConflict = _Conflict
        calls = {"reserve": 0}
        def _reserve(homes):
            calls["reserve"] += 1
            if not fx.get("reserve_ok"):
                raise _Conflict("held")
        stub.process_ownership = types.SimpleNamespace(reserve=_reserve)
        saved_mod = sys.modules.get("gateway.runtime_ownership")
        saved_clear = mod._clear_running_pid_cache
        saved_home = mod._get_process_hermes_home
        try:
            sys.modules["gateway.runtime_ownership"] = stub
            mod._clear_running_pid_cache = lambda: None
            mod._get_process_hermes_home = lambda: Path("/home/u/.hermes")
            r = self._fn()
            return "%s|%d" % (r, calls["reserve"])
        finally:
            if saved_mod is None:
                sys.modules.pop("gateway.runtime_ownership", None)
            else:
                sys.modules["gateway.runtime_ownership"] = saved_mod
            mod._clear_running_pid_cache = saved_clear
            mod._get_process_hermes_home = saved_home

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
