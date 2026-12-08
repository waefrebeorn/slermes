"""twin for hermes_cli/local_runtime/supervisor.py:_free_port."""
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
    PY_MODULE = "hermes_cli/local_runtime/supervisor.py"
    PY_FN = "_free_port"
    C_FN = "_free_port"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn() > 0)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
