"""twin for agent/auxiliary_client.py:_set_relay_auxiliary_route."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_set_relay_auxiliary_route"
    C_FN = "*auxc_relay_set_route_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        ctx = dict(fx.get("context") or {})
        token = mod._RELAY_AUX_CALL_CONTEXT.set(ctx)
        try:
            self._fn(fx.get("provider"), fx.get("model"), fx.get("api_mode"))
            return json.dumps(ctx)
        finally:
            mod._RELAY_AUX_CALL_CONTEXT.reset(token)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
