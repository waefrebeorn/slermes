"""twin for agent/auxiliary_client.py:_record_route_info."""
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
    PY_FN = "_record_route_info"
    C_FN = "*auxc_record_route_info_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        ri = dict(fx["route_info"]) if isinstance(fx.get("route_info"), dict) else None
        self._fn(ri, fx.get("provider"), fx.get("model"))
        return "none" if ri is None else json.dumps(ri)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
