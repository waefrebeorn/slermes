"""twin for agent/memory_manager.py:initialize_all."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/memory_manager.py"
    PY_FN = "initialize_all"
    C_FN = "initialize_all"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("MemoryManager")
        if owner_cls is None:
            for _v in vars(self._mod).values():
                if isinstance(_v, type) and "initialize_all" in vars(_v):
                    owner_cls = _v
                    break
        if owner_cls is None:
            return "noclass"
        mod = self._mod
        stub = types.ModuleType("hermes_constants")
        stub.get_hermes_home = lambda: Path(tempfile.mkdtemp())
        saved_const = sys.modules.get("hermes_constants")
        saved_scope = getattr(mod, "bound_scope", None)
        obj = object.__new__(owner_cls)
        obj._providers = []
        obj._each_provider = lambda *a, **kw: []
        try:
            sys.modules["hermes_constants"] = stub
            if saved_scope is not None:
                mod.bound_scope = lambda home, identity=None: None
            r = obj.initialize_all(fx.get("session_id") or "s1")
            return "returned" if r is None else "value"
        finally:
            if saved_const is None:
                sys.modules.pop("hermes_constants", None)
            else:
                sys.modules["hermes_constants"] = saved_const
            if saved_scope is not None:
                mod.bound_scope = saved_scope

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
