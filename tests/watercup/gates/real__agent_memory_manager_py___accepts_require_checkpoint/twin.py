"""twin for agent/memory_manager.py:_accepts_require_checkpoint."""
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
    PY_MODULE = "agent/memory_manager.py"
    PY_FN = "_accepts_require_checkpoint"
    C_FN = "_accepts_require_checkpoint"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(lambda **kw: None))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
