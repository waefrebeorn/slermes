"""twin for cron/scheduler.py:_detect_gateway_code_skew."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cron/scheduler.py"
    PY_FN = "_detect_gateway_code_skew"
    C_FN = "_detect_gateway_code_skew"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("gateway.code_skew")
        def _detect():
            if fx.get("raises"):
                raise RuntimeError("boom")
            return tuple(fx.get("skew") or [])
        stub.detect_code_skew = _detect
        saved_cs = sys.modules.get("gateway.code_skew")
        try:
            sys.modules["gateway.code_skew"] = stub
            r = self._fn()
            return "None" if r is None else "|".join(str(x) for x in r)
        finally:
            if saved_cs is None:
                sys.modules.pop("gateway.code_skew", None)
            else:
                sys.modules["gateway.code_skew"] = saved_cs

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
