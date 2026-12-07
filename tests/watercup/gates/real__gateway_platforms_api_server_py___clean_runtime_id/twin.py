"""twin for gateway/platforms/api_server.py:_clean_runtime_id."""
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
    PY_FN = "_clean_runtime_id"
    C_FN = "gw_apis_clean_runtime_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        R = object.__new__(mod.APIServerAdapter)
        return R._clean_runtime_id(fx.get("value"), max_len=int(fx.get("max_len") or 200))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
