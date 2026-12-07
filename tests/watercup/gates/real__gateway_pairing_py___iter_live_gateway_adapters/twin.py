"""twin for gateway/pairing.py:_iter_live_gateway_adapters."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/pairing.py"
    PY_FN = "_iter_live_gateway_adapters"
    C_FN = "_iter_live_gateway_adapters"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("gateway.run")
        stub._gateway_runner_ref = lambda: None
        saved = sys.modules.get("gateway.run")
        try:
            sys.modules["gateway.run"] = stub
            r = list(self._fn())
            return "count:%d" % len(r)
        finally:
            if saved is None:
                sys.modules.pop("gateway.run", None)
            else:
                sys.modules["gateway.run"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
