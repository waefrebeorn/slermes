"""twin for agent/memory_manager.py:flush_pending."""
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
    PY_FN = "flush_pending"
    C_FN = "flush_pending"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("MemoryManager")
        if owner_cls is None:
            for _v in vars(self._mod).values():
                if isinstance(_v, type) and "flush_pending" in vars(_v):
                    owner_cls = _v
                    break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._sync_executor = None
        return str(obj.flush_pending())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
