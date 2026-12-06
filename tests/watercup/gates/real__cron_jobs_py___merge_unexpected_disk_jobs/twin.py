"""twin for cron/jobs.py:_merge_unexpected_disk_jobs."""
import json
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

def _sandbox(mod, raw):
    tmp = tempfile.mkdtemp(prefix="wc_merge_")
    cron_dir = Path(tmp) / "cron"
    cron_dir.mkdir(parents=True, exist_ok=True)
    jobs_file = cron_dir / "jobs.json"
    if raw is not None:
        jobs_file.write_text(raw, encoding="utf-8")
    return mod._CronStorePaths(cron_dir, jobs_file, cron_dir / "output")


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_merge_unexpected_disk_jobs"
    C_FN = "cronjobs_merge_unexpected_disk_jobs"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        store = _sandbox(mod, fx.get("disk"))
        saved_store = mod._current_cron_store
        try:
            mod._current_cron_store = lambda: store
            try:
                mod._jobs_lock_state.load_stamp = None
            except Exception:
                pass
            try:
                r = self._fn(fx.get("jobs", []), removed_ids=fx.get("removed"))
            except RuntimeError:
                return "raise:corrupt"
            return json.dumps(r)
        finally:
            mod._current_cron_store = saved_store

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
