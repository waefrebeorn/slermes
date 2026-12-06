"""twin for agent/auxiliary_client.py:_aux_stream_total_ceiling."""
import json
import os
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_aux_stream_total_ceiling"
    C_FN = "aux__aux_stream_total_ceiling"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return "%g" % self._fn(fx.get("t"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
