"""twin for agent/auxiliary_client.py:_compression_fast_lane_controls."""
import json
import os
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_compression_fast_lane_controls"
    C_FN = "*auxc_compression_fast_lane_controls_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("task"), actual_provider=fx.get("actual_provider") or "", actual_model=fx.get("actual_model"), requested_provider=fx.get("requested_provider"), requested_model=fx.get("requested_model"), route_config=fx.get("route_config") or {}, leak_guard_config=fx.get("leak_guard") or {}, max_tokens=fx.get("max_tokens"), extra_body=fx.get("extra_body") or {})
        return "%s|%s" % (r[0] if r[0] is not None else "none", json.dumps(r[1]))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
