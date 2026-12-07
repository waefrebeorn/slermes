"""twin for cron/scheduler.py:_mark_incident_alerted."""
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
    PY_FN = "_mark_incident_alerted"
    C_FN = "_mark_incident_alerted"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("cron.incidents")
        calls = []
        stub.set_incident_state = lambda iid, state: calls.append((iid, state))
        saved_inc = sys.modules.get("cron.incidents")
        try:
            sys.modules["cron.incidents"] = stub
            self._fn(fx.get("incident_id"))
            return ",".join("%s:%s" % c for c in calls) if calls else "noop"
        finally:
            if saved_inc is None:
                sys.modules.pop("cron.incidents", None)
            else:
                sys.modules["cron.incidents"] = saved_inc

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
