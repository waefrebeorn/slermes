"""twin for agent/tool_executor.py:_is_interpreter_shutdown_submit_error."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/tool_executor.py"
    PY_FN = "_is_interpreter_shutdown_submit_error"
    C_FN = "_is_interpreter_shutdown_submit_error"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(RuntimeError("boom")))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
