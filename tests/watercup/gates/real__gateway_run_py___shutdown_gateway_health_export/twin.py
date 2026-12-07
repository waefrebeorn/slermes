"""twin for gateway/run.py:_shutdown_gateway_health_export."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_shutdown_gateway_health_export"
    C_FN = "*gw_health_shutdown_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        calls = []
        class _RT:
            def shutdown(self):
                calls.append(1)
                if fx.get("raises"):
                    raise RuntimeError("boom")
        runner = types.SimpleNamespace(_gateway_health_export_runtime=_RT() if fx.get("has_runtime") else None)
        self._fn(runner)
        if not fx.get("has_runtime"):
            return "none"
        return "swallowed" if fx.get("raises") else "shutdown"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
