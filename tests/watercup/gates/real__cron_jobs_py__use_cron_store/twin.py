"""twin for cron/jobs.py:use_cron_store."""
import json
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "use_cron_store"
    C_FN = "cronjobs_current_cron_store_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        with mod.use_cron_store(fx["home"]):
            return str(mod._current_cron_store().cron_dir).replace("\\", "/")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
