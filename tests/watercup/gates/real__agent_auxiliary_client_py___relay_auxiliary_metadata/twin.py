"""twin for agent/auxiliary_client.py:_relay_auxiliary_metadata."""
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
    PY_FN = "_relay_auxiliary_metadata"
    C_FN = "*auxc_relay_metadata_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        ctx = dict(fx.get("context") or {})
        token = mod._RELAY_AUX_CALL_CONTEXT.set(ctx)
        try:
            r = self._fn(provider=fx.get("provider"), api_mode=fx.get("api_mode"))
            if r is None:
                return "none"
            meta = r[2]
            return "|".join([r[0], r[1], meta.get("api_mode") or "", meta.get("api_request_id") or "", meta.get("call_role") or "", "%d" % (meta.get("retry_count") or 0), meta.get("auxiliary_task") or ""])
        finally:
            mod._RELAY_AUX_CALL_CONTEXT.reset(token)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
