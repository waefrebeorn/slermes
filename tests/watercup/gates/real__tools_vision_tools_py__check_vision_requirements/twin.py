"""twin for tools/vision_tools.py:check_vision_requirements."""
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
    PY_FN = "check_vision_requirements"
    C_FN = "check_vision_requirements"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        self._mod._should_use_native_vision_fast_path = lambda: True
        return str(self._fn())


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
