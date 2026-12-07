"""twin for agent/relay_runtime.py:has_active_turn."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/relay_runtime.py"
    PY_FN = "has_active_turn"
    C_FN = "has_active_turn"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "has_active_turn" in vars(_v):
                owner_cls = _v
                break
        import threading as _th
        obj = object.__new__(owner_cls)
        obj._active_turns = {("prof", "sess"): {123}} if fx.get("present") else {}
        obj._active_turns_lock = _th.Lock()
        return str(obj.has_active_turn(profile_key="prof", session_id="sess"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
