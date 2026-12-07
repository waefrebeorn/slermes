"""twin for hermes_cli/goals.py:add_subgoal."""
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
    PY_FN = "add_subgoal"
    C_FN = "add_subgoal"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "add_subgoal" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        state = types.SimpleNamespace(subgoals=[])
        obj = object.__new__(owner_cls)
        obj._require_goal = lambda: state
        obj._save = lambda: None
        r = obj.add_subgoal(fx.get("text") or "criterion one")
        return "%s|%d" % (r, len(state.subgoals))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
