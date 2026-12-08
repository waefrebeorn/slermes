"""twin for tools/vision_tools.py:_vision_analyze_native."""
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
    PY_FN = "_vision_analyze_native"
    C_FN = "_vision_analyze_native"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = asyncio.run(self._fn("", "q"))
        return str(r)[:80]


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
