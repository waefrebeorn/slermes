"""twin for agent/auxiliary_client.py:_warn_paid_lane_once."""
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
    PY_FN = "_warn_paid_lane_once"
    C_FN = "*auxc_warn_paid_lane_once_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = set(mod._paid_lane_warned)
        try:
            mod._paid_lane_warned.clear()
            out = []
            for m in fx.get("models") or []:
                self._fn(m)
                out.append("%d" % len(mod._paid_lane_warned))
            return ",".join(out)
        finally:
            mod._paid_lane_warned.clear()
            mod._paid_lane_warned.update(saved)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
