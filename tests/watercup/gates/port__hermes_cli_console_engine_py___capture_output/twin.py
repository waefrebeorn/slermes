"""twin for hermes_cli/console_engine.py:_capture_output."""
import contextlib
import io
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
    PY_MODULE = "hermes_cli/console_engine.py"
    PY_FN = "_capture_output"
    C_FN = "_capture_output"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        def _fn():
            print("hi")
        return str(self._fn(_fn))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
