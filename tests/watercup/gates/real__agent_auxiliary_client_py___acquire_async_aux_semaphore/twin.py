"""twin for agent/auxiliary_client.py:_acquire_async_aux_semaphore."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_acquire_async_aux_semaphore"
    C_FN = "_acquire_async_aux_semaphore"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._get_task_max_concurrency
        try:
            mod._get_task_max_concurrency = lambda task: 2
            r = self._fn(fx.get("task"))
            return "None" if r is None else "sem"
        finally:
            mod._get_task_max_concurrency = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
