"""twin for agent/context_compressor.py:take_pinned_summary_route."""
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
    PY_FN = "take_pinned_summary_route"
    C_FN = "take_pinned_summary_route"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        with mod.pin_summary_route({"k": 1}):
            first = mod.take_pinned_summary_route()
            second = mod.take_pinned_summary_route()
        first_s = ",".join("%s=%s" % (k, first.get(k)) for k in sorted(first)) if first else "None"
        return "%s|%s" % (first_s, second)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
