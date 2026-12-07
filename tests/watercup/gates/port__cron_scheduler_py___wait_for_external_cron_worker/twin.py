"""twin for cron/scheduler.py:_wait_for_external_cron_worker."""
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
    PY_FN = "_wait_for_external_cron_worker"
    C_FN = "_wait_for_external_cron_worker"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = types.ModuleType("cron.scheduler_adoption")
        class _NeverAdopted(Exception):
            pass
        stub.WorkerNeverAdoptedError = _NeverAdopted
        saved_ad = sys.modules.get("cron.scheduler_adoption")
        saved_body = getattr(mod, "_wait_for_external_cron_worker_body", None)
        try:
            sys.modules["cron.scheduler_adoption"] = stub
            if saved_body is not None:
                mod._wait_for_external_cron_worker_body = lambda process, execution_id=None, stderr_path=None: True
            r = self._fn(types.SimpleNamespace(), execution_id="exec1")
            return str(r)
        finally:
            if saved_ad is None:
                sys.modules.pop("cron.scheduler_adoption", None)
            else:
                sys.modules["cron.scheduler_adoption"] = saved_ad
            if saved_body is not None:
                mod._wait_for_external_cron_worker_body = saved_body

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
