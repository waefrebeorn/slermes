"""twin for tools/kanban_tools.py:_worker_run_id."""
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
    PY_FN = "_worker_run_id"
    C_FN = "_worker_run_id"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        for _k in list(os.environ):
            if _k.startswith("HERMES_KANBAN"):
                os.environ.pop(_k, None)
        return "None" if self._fn("t1") is None else str(self._fn("t1"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
