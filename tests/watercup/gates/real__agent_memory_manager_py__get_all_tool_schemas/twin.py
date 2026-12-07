"""twin for agent/memory_manager.py:get_all_tool_schemas."""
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
    PY_FN = "get_all_tool_schemas"
    C_FN = "get_all_tool_schemas"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("MemoryManager")
        if owner_cls is None:
            for _v in vars(self._mod).values():
                if isinstance(_v, type) and "get_all_tool_schemas" in vars(_v):
                    owner_cls = _v
                    break
        if owner_cls is None:
            return "noclass"
        stub_ts = types.ModuleType("toolsets")
        stub_ts._HERMES_CORE_TOOLS = set()
        saved_ts = sys.modules.get("toolsets")
        obj = object.__new__(owner_cls)
        obj._providers = []
        try:
            sys.modules["toolsets"] = stub_ts
            r = obj.get_all_tool_schemas()
            return "count:%d" % len(r) if isinstance(r, list) else str(r)
        finally:
            if saved_ts is None:
                sys.modules.pop("toolsets", None)
            else:
                sys.modules["toolsets"] = saved_ts

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
