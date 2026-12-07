"""twin for cron/scheduler.py:drain_delivery_queue."""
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
    PY_FN = "drain_delivery_queue"
    C_FN = "drain_delivery_queue"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("cron.delivery_queue")
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        stub._path = lambda: td / "missing-queue.db"
        stub.drain = lambda *a, **kw: 99
        saved_dq = sys.modules.get("cron.delivery_queue")
        try:
            sys.modules["cron.delivery_queue"] = stub
            return str(self._fn({}, None))
        finally:
            if saved_dq is None:
                sys.modules.pop("cron.delivery_queue", None)
            else:
                sys.modules["cron.delivery_queue"] = saved_dq

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
