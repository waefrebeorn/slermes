"""twin for hermes_cli/goals.py:to_json."""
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
    PY_FN = "to_json"
    C_FN = "to_json"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod).get("GoalState")
        if cls is None:
            return "noclass"
        obj = cls(goal=fx.get("goal") or "g1")
        data = json.loads(obj.to_json())
        return str(data.get("goal"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
