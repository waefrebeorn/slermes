"""twin for gateway/run.py:_gateway_stderr_formatter."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_gateway_stderr_formatter"
    C_FN = "gw_active_profile_core"

    def call(self, inp, inputs, idx=0):
        mod = self._mod
        f = self._fn()
        return type(f).__name__ + "|" + f._style._fmt

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
