"""twin for cron/scheduler.py:_run_external_worker_payload."""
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
    PY_FN = "_run_external_worker_payload"
    C_FN = "_run_external_worker_payload"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        r = self._fn(td / "missing-payload.json", td / "ack.json")
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
