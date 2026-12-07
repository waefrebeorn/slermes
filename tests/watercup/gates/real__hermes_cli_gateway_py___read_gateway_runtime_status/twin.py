"""twin for hermes_cli/gateway.py:_read_gateway_runtime_status."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway.py"
    PY_FN = "_read_gateway_runtime_status"
    C_FN = "_read_gateway_runtime_status"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("gateway.status")
        stub.read_runtime_status = lambda: fx.get("state")
        saved = sys.modules.get("gateway.status")
        try:
            sys.modules["gateway.status"] = stub
            r = self._fn()
            if not isinstance(r, dict):
                return "none"
            return "dict|%s" % (r.get("gateway_state") or "none")
        finally:
            if saved is None:
                sys.modules.pop("gateway.status", None)
            else:
                sys.modules["gateway.status"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
