"""twin for cron/scheduler.py:_wait_for_external_cron_worker_body."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cron/scheduler.py"
    PY_FN = "_wait_for_external_cron_worker_body"
    C_FN = "_wait_for_external_cron_worker_body"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        proc = types.SimpleNamespace(poll=lambda: 0, wait=lambda timeout=None: 0)
        mod = self._mod
        saved_exec = getattr(mod, "get_execution", None)
        try:
            if saved_exec is not None:
                mod.get_execution = lambda execution_id: {"status": "completed"}
            r = self._fn(proc, execution_id="exec1")
        finally:
            if saved_exec is not None:
                mod.get_execution = saved_exec
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
