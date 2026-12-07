"""twin for agent/auxiliary_client.py:_fast_lane_config_fields."""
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
    PY_FN = "_fast_lane_config_fields"
    C_FN = "*auxc_fast_lane_config_fields_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("cfg") or {})
        return "%s|%s|%d" % (r[0], r[1], 1 if r[2] else 0)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
