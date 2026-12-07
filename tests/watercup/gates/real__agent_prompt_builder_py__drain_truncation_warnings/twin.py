"""twin for agent/prompt_builder.py:drain_truncation_warnings."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/prompt_builder.py"
    PY_FN = "drain_truncation_warnings"
    C_FN = "drain_truncation_warnings"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        var = getattr(mod, "_truncation_warnings", None)
        token = var.set(["w1"]) if var is not None else None
        try:
            r = self._fn()
            return "count:%d" % len(r) if isinstance(r, list) else str(r)
        finally:
            if var is not None and token is not None:
                var.reset(token)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
