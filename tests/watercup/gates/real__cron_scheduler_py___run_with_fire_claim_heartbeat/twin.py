"""twin for cron/scheduler.py:_run_with_fire_claim_heartbeat."""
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
    PY_FN = "_run_with_fire_claim_heartbeat"
    C_FN = "_run_with_fire_claim_heartbeat"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        calls = []
        def _run(owner):
            calls.append(owner)
            return True
        r = self._fn(fx.get("job") or {}, _run)
        return "%s|%s" % (r, calls[0] if calls else "none")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
