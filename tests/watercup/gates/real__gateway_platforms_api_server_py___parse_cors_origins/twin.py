"""twin for gateway/platforms/api_server.py:_parse_cors_origins."""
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
    PY_FN = "_parse_cors_origins"
    C_FN = "gw_apis_parse_cors_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        R = object.__new__(mod.APIServerAdapter)
        r = R._parse_cors_origins(fx.get("value"))
        return "|".join(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
