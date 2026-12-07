"""twin for agent/checkpoints/manager.py:_dir_file_count."""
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
    PY_FN = "_dir_file_count"
    C_FN = "_dir_file_count"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(str(Path(tempfile.mkdtemp()))))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
