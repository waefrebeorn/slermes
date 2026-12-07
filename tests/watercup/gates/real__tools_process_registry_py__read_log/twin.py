"""twin for tools/process_registry.py:read_log."""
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
    PY_FN = "read_log"
    C_FN = "read_log"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod)["ProcessRegistry"]
        obj = object.__new__(cls)
        obj.get = lambda session_id: None
        r = obj.read_log(fx.get("session_id") or "nope")
        return "notfound" if isinstance(r, dict) and ("error" in r or "status" in r) else "other"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
