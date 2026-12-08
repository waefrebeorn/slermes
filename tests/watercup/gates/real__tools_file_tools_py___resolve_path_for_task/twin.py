"""twin for tools/file_tools.py:_resolve_path_for_task."""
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
    PY_MODULE = "tools/file_tools.py"
    PY_FN = "_resolve_path_for_task"
    C_FN = "_resolve_path_for_task"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("path") or "C:/a/../b.txt")
        return str(Path(r).name)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
