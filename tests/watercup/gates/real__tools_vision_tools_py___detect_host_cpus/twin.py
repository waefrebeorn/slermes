"""twin for tools/vision_tools.py:_detect_host_cpus."""
import asyncio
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
    PY_FN = "_detect_host_cpus"
    C_FN = "_detect_host_cpus"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn() >= 1)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
