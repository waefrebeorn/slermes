"""twin for agent/memory_manager.py:notify_memory_tool_write."""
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
    PY_FN = "notify_memory_tool_write"
    C_FN = "notify_memory_tool_write"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("MemoryManager")
        if owner_cls is None:
            for _v in vars(self._mod).values():
                if isinstance(_v, type) and "notify_memory_tool_write" in vars(_v):
                    owner_cls = _v
                    break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        saved_succeeded = getattr(owner_cls, "_memory_tool_result_succeeded", None)
        try:
            if saved_succeeded is not None:
                owner_cls._memory_tool_result_succeeded = staticmethod(lambda result: False)
            r = obj.notify_memory_tool_write(fx.get("tool_result") or "{}", {})
            return "returned" if r is None else "value"
        finally:
            if saved_succeeded is not None:
                owner_cls._memory_tool_result_succeeded = saved_succeeded

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
