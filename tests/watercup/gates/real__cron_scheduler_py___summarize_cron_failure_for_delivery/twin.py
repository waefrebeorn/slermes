"""twin for cron/scheduler.py:_summarize_cron_failure_for_delivery."""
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
    PY_FN = "_summarize_cron_failure_for_delivery"
    C_FN = "_summarize_cron_failure_for_delivery"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("job") or {}, fx.get("error"))
        return "timeout" if "timed out" in r.lower() else "other:%s" % r[:40]

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
