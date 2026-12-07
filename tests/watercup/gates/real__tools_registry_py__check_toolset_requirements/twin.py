"""twin for tools/registry.py:check_toolset_requirements."""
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
    PY_FN = "check_toolset_requirements"
    C_FN = "check_toolset_requirements"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "check_toolset_requirements" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        import threading as _th
        obj._lock = _th.Lock()
        e = types.SimpleNamespace(name="a", toolset="ts", check_fn=None, requires_env=None)
        obj._tools = {"a": e}
        obj._scoped_tools = {}
        mod = self._mod
        saved_home = getattr(mod, "hermes_home_key", None)
        saved_slot = getattr(mod, "_session_slot_key", None)
        try:
            if saved_home is not None:
                mod.hermes_home_key = lambda scope=None: "home"
            if saved_slot is not None:
                mod._session_slot_key = lambda: "slot"
            r = obj.check_toolset_requirements()
            return ",".join(sorted(r.keys())) if isinstance(r, dict) else str(r)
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
