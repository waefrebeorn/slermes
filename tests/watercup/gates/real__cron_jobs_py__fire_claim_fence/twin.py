"""twin for cron/jobs.py:fire_claim_fence."""
import json
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

def _sandbox(mod, jobs):
    tmp = tempfile.mkdtemp(prefix="wc_lock_")
    cron_dir = Path(tmp) / "cron"
    cron_dir.mkdir(parents=True, exist_ok=True)
    jobs_file = cron_dir / "jobs.json"
    jobs_file.write_text(json.dumps({"jobs": jobs}), encoding="utf-8")
    return mod._CronStorePaths(cron_dir, jobs_file, cron_dir / "output"), jobs_file, cron_dir


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "fire_claim_fence"
    C_FN = "cron_jobs_fire_claim_fence"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        store, jobs_file, _cd = _sandbox(mod, fx.get("jobs", []))
        saved = mod._current_cron_store
        try:
            mod._current_cron_store = lambda: store
            with mod.fire_claim_fence(fx.get("id"), expected_owner=fx.get("owner")) as owns:
                return "1" if owns else "0"
        finally:
            mod._current_cron_store = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
