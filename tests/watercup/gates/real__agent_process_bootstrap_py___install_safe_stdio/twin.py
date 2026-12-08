"""twin for agent/process_bootstrap.py:_install_safe_stdio."""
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
    PY_MODULE = "agent/process_bootstrap.py"
    PY_FN = "_install_safe_stdio"
    C_FN = "_install_safe_stdio"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        _so, _se = sys.stdout, sys.stderr
        try:
            r = self._fn()
            return "returned" if r is None else "value"
        finally:
            sys.stdout, sys.stderr = _so, _se

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
