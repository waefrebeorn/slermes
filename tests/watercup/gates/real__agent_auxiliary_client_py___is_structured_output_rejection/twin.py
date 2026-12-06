"""twin for agent/auxiliary_client.py:_is_structured_output_rejection."""
import json
import sys
import tempfile
import time as _time_mod
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_is_structured_output_rejection"
    C_FN = "auxc_is_structured_output_rejection_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        exc = ValueError(fx.get("m") or "")
        if fx.get("status") is not None:
            exc.status_code = fx["status"]
        return "1" if self._fn(exc) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
