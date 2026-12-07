"""twin for tools/registry.py:get_available_toolsets."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/registry.py"
    PY_FN = "get_available_toolsets"
    C_FN = "get_available_toolsets"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "get_available_toolsets" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        import threading as _th
        obj._lock = _th.Lock()
        e1 = types.SimpleNamespace(name="a", toolset="ts1", check_fn=None, requires_env=None)
        e2 = types.SimpleNamespace(name="b", toolset="ts2", check_fn=None, requires_env=None)
        obj._tools = {"a": e1, "b": e2}
        obj._scoped_tools = {}
        mod = self._mod
        saved_home = getattr(mod, "hermes_home_key", None)
        saved_slot = getattr(mod, "_session_slot_key", None)
        try:
            if saved_home is not None:
                mod.hermes_home_key = lambda scope=None: "home"
            if saved_slot is not None:
                mod._session_slot_key = lambda: "slot"
            r = obj.get_available_toolsets()
            return ",".join(sorted(r))
        finally:
            if saved_home is not None:
                mod.hermes_home_key = saved_home
            if saved_slot is not None:
                mod._session_slot_key = saved_slot


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
