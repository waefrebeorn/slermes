"""twin for agent/auxiliary_client.py:_relay_auxiliary_call."""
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
    PY_FN = "_relay_auxiliary_call"
    C_FN = "_relay_auxiliary_call"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        wrapped = self._fn(lambda x: x + 1)
        return str(wrapped(41))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
