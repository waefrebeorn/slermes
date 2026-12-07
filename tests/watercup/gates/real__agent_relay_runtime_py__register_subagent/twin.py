"""twin for agent/relay_runtime.py:register_subagent."""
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
    PY_FN = "register_subagent"
    C_FN = "register_subagent"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "register_subagent" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        r = obj.register_subagent(fx.get("event") or {})
        return "None" if r is None else "session"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
