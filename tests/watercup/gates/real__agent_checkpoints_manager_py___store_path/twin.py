"""twin for agent/checkpoints/manager.py:_store_path."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/checkpoints/manager.py"
    PY_FN = "_store_path"
    C_FN = "_store_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(Path(tempfile.mkdtemp()))
        return str(Path(r).name)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
