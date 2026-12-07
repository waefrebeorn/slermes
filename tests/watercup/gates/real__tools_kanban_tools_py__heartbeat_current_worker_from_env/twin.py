"""twin for tools/kanban_tools.py:heartbeat_current_worker_from_env."""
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
    PY_FN = "heartbeat_current_worker_from_env"
    C_FN = "heartbeat_current_worker_from_env"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        for _k in list(os.environ):
            if _k.startswith("HERMES_KANBAN"):
                os.environ.pop(_k, None)
        try:
            r = self._fn()
            return str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
