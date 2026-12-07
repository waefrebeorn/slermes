"""twin for agent/memory_manager.py:commit_session_boundary_async."""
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
    PY_FN = "commit_session_boundary_async"
    C_FN = "commit_session_boundary_async"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("MemoryManager")
        if owner_cls is None:
            for _v in vars(self._mod).values():
                if isinstance(_v, type) and "commit_session_boundary_async" in vars(_v):
                    owner_cls = _v
                    break
        if owner_cls is None:
            return "noclass"
        calls = []
        obj = object.__new__(owner_cls)
        obj._submit_background = lambda fn, kind="write": calls.append(kind)
        obj._fork_turn_hooks_suppressed = lambda: False
        try:
            r = obj.commit_session_boundary_async([], new_session_id="s2")
            return "calls:%d" % len(calls)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
