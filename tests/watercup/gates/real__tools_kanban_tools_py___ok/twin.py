"""twin for tools/kanban_tools.py:_ok."""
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
    PY_MODULE = "tools/kanban_tools.py"
    PY_FN = "_ok"
    C_FN = "_ok"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(task_id=fx.get("task_id") or "t1"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
