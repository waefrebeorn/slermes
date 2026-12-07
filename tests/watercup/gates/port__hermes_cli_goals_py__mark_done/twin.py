"""twin for hermes_cli/goals.py:mark_done."""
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
    PY_FN = "mark_done"
    C_FN = "mark_done"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "mark_done" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        state = types.SimpleNamespace(status="active", last_verdict=None, last_reason=None)
        obj = object.__new__(owner_cls)
        obj._state = state
        obj._save = lambda: None
        r = obj.mark_done(fx.get("reason") or "done-reason")
        return "%s|%s" % (state.status, state.last_reason)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
