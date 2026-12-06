"""twin for agent/auxiliary_client.py:_model_recency_key."""
import json
import os
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_model_recency_key"
    C_FN = "auxc_model_recency_key_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        key = self._fn(fx.get("m") or "")
        return "|".join(("0:" + part[2]) if part[0] == 0 else ("1:%g" % part[1]) for part in key)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
