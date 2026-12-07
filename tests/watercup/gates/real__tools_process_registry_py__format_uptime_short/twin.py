"""twin for tools/process_registry.py:format_uptime_short."""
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
    PY_FN = "format_uptime_short"
    C_FN = "format_uptime_short"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod)["ProcessRegistry"]
        fn = getattr(cls, "format_uptime_short", None) or getattr(self._mod, "format_uptime_short", None)
        return str(fn(float(fx.get("seconds") or 3661)))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
