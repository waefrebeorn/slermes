"""twin for cron/scheduler.py:_upsert_incident_for_failure."""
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
    PY_FN = "_upsert_incident_for_failure"
    C_FN = "_upsert_incident_for_failure"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("cron.incidents")
        stub.upsert_incident = lambda jid, err, job_name=None, output_file=None, failure_type=None: ("inc1", True)
        stub.get_incident = lambda iid: {"state": fx.get("state") or "open"}
        saved_inc = sys.modules.get("cron.incidents")
        mod = self._mod
        saved_withheld = getattr(mod, "_repeat_alert_withheld", None)
        try:
            sys.modules["cron.incidents"] = stub
            if saved_withheld is not None:
                mod._repeat_alert_withheld = lambda incident: False
            withheld, iid = self._fn(fx.get("job") or {"id": "j1"}, fx.get("error") or "boom")
            return "%s|%s" % (withheld, iid)
        finally:
            if saved_inc is None:
                sys.modules.pop("cron.incidents", None)
            else:
                sys.modules["cron.incidents"] = saved_inc
            if saved_withheld is not None:
                mod._repeat_alert_withheld = saved_withheld

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
