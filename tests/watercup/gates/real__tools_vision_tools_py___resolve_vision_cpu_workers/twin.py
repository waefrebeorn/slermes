"""twin for tools/vision_tools.py:_resolve_vision_cpu_workers."""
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
    PY_MODULE = "tools/vision_tools.py"
    PY_FN = "_resolve_vision_cpu_workers"
    C_FN = "_resolve_vision_cpu_workers"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn() >= 1)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
