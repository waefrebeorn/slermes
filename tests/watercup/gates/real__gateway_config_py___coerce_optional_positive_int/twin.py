"""twin for gateway/config.py:_coerce_optional_positive_int."""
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
    PY_MODULE = "gateway/config.py"
    PY_FN = "_coerce_optional_positive_int"
    C_FN = "_coerce_optional_positive_int"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return "None" if self._fn(fx.get("value") if "value" in fx else None, fx.get("key") or "k") is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
