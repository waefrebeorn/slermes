"""twin for gateway/platforms/api_server.py:_parse_nonnegative_int."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/api_server.py"
    PY_FN = "_parse_nonnegative_int"
    C_FN = "gw_apis_parse_nonneg_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        R = object.__new__(mod.APIServerAdapter)
        return str(R._parse_nonnegative_int(fx.get("value"), int(fx.get("default_v") or 0), int(fx.get("maximum") or 0)))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
