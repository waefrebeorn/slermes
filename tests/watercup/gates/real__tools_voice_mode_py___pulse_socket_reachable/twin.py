"""twin for speech/voice/mode.py:_pulse_socket_reachable."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "speech/voice/mode.py"
    PY_FN = "_pulse_socket_reachable"
    C_FN = "_pulse_socket_reachable"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_pulse_socket_candidates", None)
        try:
            if saved is not None:
                mod._pulse_socket_candidates = lambda: []
            return str(self._fn())
        finally:
            if saved is not None:
                mod._pulse_socket_candidates = saved


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
