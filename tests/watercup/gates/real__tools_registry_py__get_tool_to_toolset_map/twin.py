"""twin for tools/registry.py:get_tool_to_toolset_map."""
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
    PY_FN = "get_tool_to_toolset_map"
    C_FN = "get_tool_to_toolset_map"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "get_tool_to_toolset_map" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        import threading as _th
        obj._lock = _th.RLock()
        e1 = types.SimpleNamespace(name="a", toolset="ts1")
        e2 = types.SimpleNamespace(name="b", toolset="ts2")
        obj._tools = {"a": e1, "b": e2}
        obj._scoped_tools = {}
        saved_home = getattr(self._mod, "hermes_home_key", None)
        saved_slot = getattr(self._mod, "_session_slot_key", None)
        try:
            if saved_home is not None:
                self._mod.hermes_home_key = lambda scope=None: "home"
            if saved_slot is not None:
                self._mod._session_slot_key = lambda: "slot"
            r = obj.get_tool_to_toolset_map()
            return ",".join("%s=%s" % (k, r[k]) for k in sorted(r.keys())) if isinstance(r, dict) else str(r)
        finally:
            if saved_home is not None:
                self._mod.hermes_home_key = saved_home
            if saved_slot is not None:
                self._mod._session_slot_key = saved_slot


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
