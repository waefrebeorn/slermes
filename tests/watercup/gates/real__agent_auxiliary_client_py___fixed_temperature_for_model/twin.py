"""twin for agent/auxiliary_client.py:_fixed_temperature_for_model."""
import json
import sys
import tempfile
import time as _time_mod
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_fixed_temperature_for_model"
    C_FN = "auxc_fixed_temperature_for_model"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        r = self._fn(fx.get("m"))
        if r is getattr(mod, "OMIT_TEMPERATURE", None) or (r is not None and not isinstance(r, float)):
            return "omit"
        return "none" if r is None else "%g" % r

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
