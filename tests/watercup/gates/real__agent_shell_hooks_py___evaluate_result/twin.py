"""twin for agent/shell_hooks.py:_evaluate_result."""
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
    PY_MODULE = "agent/shell_hooks.py"
    PY_FN = "_evaluate_result"
    C_FN = "_evaluate_result"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        spec = types.SimpleNamespace(command="cmd", fail_closed=False)
        try:
            r = self._fn(spec, fx.get("r") or {})
            return "None" if r is None else "value:%s" % type(r).__name__
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
