"""twin for tools/process_registry.py:_drain_should_skip."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/process_registry.py"
    PY_FN = "_drain_should_skip"
    C_FN = "_drain_should_skip"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod)["ProcessRegistry"]
        obj = object.__new__(cls)
        obj._completion_consumed = {fx.get("session_id") or "s1"}
        obj._poll_observed = set()
        return str(obj._drain_should_skip(fx.get("session_id") or "s1"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
