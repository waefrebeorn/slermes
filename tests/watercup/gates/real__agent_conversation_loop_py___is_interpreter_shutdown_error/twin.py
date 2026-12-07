"""twin for agent/conversation_loop.py:_is_interpreter_shutdown_error."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_loop.py"
    PY_FN = "_is_interpreter_shutdown_error"
    C_FN = "_is_interpreter_shutdown_error"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(ValueError(fx.get("text") or "cannot schedule new futures")))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
