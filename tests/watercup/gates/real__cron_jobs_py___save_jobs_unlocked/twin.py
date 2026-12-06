"""twin for cron/jobs.py:_save_jobs_unlocked."""
import json
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

def _sandbox(mod, raw):
    tmp = tempfile.mkdtemp(prefix="wc_save_")
    cron_dir = Path(tmp) / "cron"
    cron_dir.mkdir(parents=True, exist_ok=True)
    jobs_file = cron_dir / "jobs.json"
    if raw is not None:
        jobs_file.write_text(raw, encoding="utf-8")
    return mod._CronStorePaths(cron_dir, jobs_file, cron_dir / "output"), jobs_file


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_save_jobs_unlocked"
    C_FN = "cronjobs_save_jobs_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        store, jobs_file = _sandbox(mod, fx.get("disk"))
        tz = timezone(timedelta(seconds=19800))
        fixed = datetime.fromisoformat(fx["_nowiso"])
        saved_store = mod._current_cron_store
        saved_now = mod._hermes_now
        try:
            mod._current_cron_store = lambda: store
            mod._hermes_now = lambda: fixed
            try:
                mod._jobs_lock_state.load_stamp = None
            except Exception:
                pass
            try:
                self._fn(fx.get("jobs", []), removed_ids=fx.get("removed"), replace=bool(fx.get("replace")))
            except RuntimeError:
                return "raise:corrupt"
            data = json.loads(jobs_file.read_text(encoding="utf-8"))
            return json.dumps(data)
        finally:
            mod._current_cron_store = saved_store
            mod._hermes_now = saved_now

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
