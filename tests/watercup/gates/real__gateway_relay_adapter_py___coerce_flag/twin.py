"""twin for gateway/relay/adapter.py:_coerce_flag."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/relay/adapter.py"
    PY_FN = "_coerce_flag"
    C_FN = "_coerce_flag"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        return "1" if mod.RelayAdapter._coerce_flag(fx.get("raw"), bool(fx.get("default"))) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
