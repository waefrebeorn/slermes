"""twin for cron/jobs.py:_jobs_lock."""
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
    PY_FN = "_jobs_lock"
    C_FN = "cronjobs_lock"

    def call(self, inp, inputs, idx=0):
        mod = self._mod
        store, _jf, cron_dir = _sandbox(mod, [])
        saved = mod._current_cron_store
        try:
            mod._current_cron_store = lambda: store
            with mod._jobs_lock():
                inside = 1 if (cron_dir / ".jobs.lock").exists() else 0
            with mod._jobs_lock():
                second = 1
            return "1:%d:%d" % (inside, second)
        finally:
            mod._current_cron_store = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
