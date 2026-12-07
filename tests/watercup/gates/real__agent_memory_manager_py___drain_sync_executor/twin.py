"""twin for agent/memory_manager.py:_drain_sync_executor."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/memory_manager.py"
    PY_FN = "_drain_sync_executor"
    C_FN = "_drain_sync_executor"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("MemoryManager")
        if owner_cls is None:
            for _v in vars(self._mod).values():
                if isinstance(_v, type) and "_drain_sync_executor" in vars(_v):
                    owner_cls = _v
                    break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._sync_executor_lock = threading.RLock()
        obj._shutting_down = False
        obj._sync_executor = None
        obj._background_futures = {}
        r = obj._drain_sync_executor()
        state = getattr(obj, "_shutdown_drain_state", {}) or {}
        return str(state.get("status"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
