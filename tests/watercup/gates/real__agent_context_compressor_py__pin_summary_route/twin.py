"""twin for agent/context_compressor.py:pin_summary_route."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "pin_summary_route"
    C_FN = "pin_summary_route"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        with mod.pin_summary_route({"k": 1}):
            route = mod.take_pinned_summary_route()
        return ",".join("%s=%s" % (k, route.get(k)) for k in sorted(route)) if route else "None"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
