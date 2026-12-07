"""twin for hermes_cli/goals.py:from_dict."""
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
    PY_FN = "from_dict"
    C_FN = "from_dict"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod).get("GoalContract") or vars(self._mod).get("GoalGate")
        if cls is None:
            return "noclass"
        r = cls.from_dict(fx.get("data"))
        return "empty" if r.render_block() == "" else "value:%s" % type(r).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
