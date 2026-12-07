"""twin for tools/process_registry.py:poll."""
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
    PY_FN = "poll"
    C_FN = "poll"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod)["ProcessRegistry"]
        obj = object.__new__(cls)
        obj.get = lambda session_id: None
        r = obj.poll(fx.get("session_id") or "nope")
        return "notfound" if isinstance(r, dict) and ("error" in r or "status" in r) else "other:%s" % str(r)[:40]

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
