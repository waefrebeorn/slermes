"""twin for tools/kanban_tools.py:_enforce_worker_task_ownership."""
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
    PY_FN = "_enforce_worker_task_ownership"
    C_FN = "_enforce_worker_task_ownership"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        os.environ.pop("HERMES_KANBAN_TASK", None)
        try:
            r = self._fn(fx.get("tid") or "t1")
            return "returned" if r is None else "value"
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
