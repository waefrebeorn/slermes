"""twin for agent/relay_runtime.py:_is_relay_wrapped_callback_error."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/relay_runtime.py"
    PY_FN = "_is_relay_wrapped_callback_error"
    C_FN = "_is_relay_wrapped_callback_error"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cb = ValueError("bad input")
        if fx.get("mode") == "same":
            return str(self._fn(cb, cb))
        if fx.get("mode") == "wrapped":
            return str(self._fn(RuntimeError(f"internal error: ValueError: {cb}"), cb))
        return str(self._fn(RuntimeError("unrelated"), cb))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
