"""twin for hermes_cli/goals.py:from_json."""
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
    PY_FN = "from_json"
    C_FN = "from_json"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod).get("GoalState")
        if cls is None:
            return "noclass"
        r = cls.from_json(fx.get("raw") or "{\"goal\": \"g1\", \"status\": \"active\"}")
        return "%s|%s" % (getattr(r, "goal", "?"), getattr(r, "status", "?"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
