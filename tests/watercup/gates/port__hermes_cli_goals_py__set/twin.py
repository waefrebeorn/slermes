"""twin for hermes_cli/goals.py:set."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/goals.py"
    PY_FN = "set"
    C_FN = "set"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "set" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj.default_max_turns = 20
        obj._save = lambda: obj._state
        r = obj.set(fx.get("goal") or "my goal")
        return "%s|%s" % (getattr(r, "goal", "?"), getattr(r, "status", "?"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
