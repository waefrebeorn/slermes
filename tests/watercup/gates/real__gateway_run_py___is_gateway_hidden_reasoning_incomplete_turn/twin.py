"""twin for gateway/run.py:_is_gateway_hidden_reasoning_incomplete_turn."""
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
    PY_FN = "_is_gateway_hidden_reasoning_incomplete_turn"
    C_FN = "gw_hidden_incomplete_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return "1" if self._fn(fx.get("result")) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
