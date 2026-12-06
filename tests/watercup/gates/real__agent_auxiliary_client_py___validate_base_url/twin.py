"""twin for agent/auxiliary_client.py:_validate_base_url."""
import json
import sys
import tempfile
import time as _time_mod
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_validate_base_url"
    C_FN = "auxc_validate_base_url"

    def call(self, inp, inputs, idx=0):
        try:
            self._fn(inp)
            return "ok"
        except RuntimeError:
            return "raise"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
