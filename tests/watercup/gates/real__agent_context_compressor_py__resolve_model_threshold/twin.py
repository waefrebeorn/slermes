"""twin for agent/context_compressor.py:resolve_model_threshold."""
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
    PY_FN = "resolve_model_threshold"
    C_FN = "resolve_model_threshold"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("model") or "", fx.get("thresholds"), fx.get("default"), fx.get("provider") or "")
        return repr(float(r))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
