"""twin for tools/registry.py:_merged_tools."""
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
    PY_FN = "_merged_tools"
    C_FN = "_merged_tools"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_merged_tools" in vars(_v):
                owner_cls = _v
                break
        mod = self._mod
        saved_home = getattr(mod, "hermes_home_key", None)
        saved_slot = getattr(mod, "_session_slot_key", None)
        obj = object.__new__(owner_cls)
        obj._tools = {"a": 1}
        obj._scoped_tools = {"home": {"b": 2}}
        try:
            if saved_home is not None:
                mod.hermes_home_key = lambda scope=None: "home"
            if saved_slot is not None:
                mod._session_slot_key = lambda: "slot"
            r = obj._merged_tools(fx.get("scope") or "scopex")
            return ",".join(sorted(r.keys()))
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
