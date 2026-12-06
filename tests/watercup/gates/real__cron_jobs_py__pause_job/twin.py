import json
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

def _kind_of(exc):
    msg = str(exc)
    name = type(exc).__name__
    if "ambiguous" in name.lower() or "is ambiguous" in msg:
        return "raise:ambiguous"
    if "Cannot resume" in msg:
        return "raise:resume-past"
    if "Cannot activate terminal" in msg:
        return "raise:terminal"
    if "is more than" in msg and "in the past" in msg:
        return "raise:past-grace"
    if "grace window" in msg:
        return "raise:past-grace-fill"
    return "raise:unknown:" + name

def _sandbox(mod, jobs):
    tmp = tempfile.mkdtemp(prefix="wc_store_")
    cron_dir = Path(tmp) / "cron"
    cron_dir.mkdir(parents=True, exist_ok=True)
    jobs_file = cron_dir / "jobs.json"
    jobs_file.write_text(json.dumps({"jobs": jobs}), encoding="utf-8")
    return mod._CronStorePaths(cron_dir, jobs_file, cron_dir / "output"), jobs_file


def _stored(jobs_file):
    try:
        data = json.loads(jobs_file.read_text(encoding="utf-8"))
        return data.get("jobs", []) if isinstance(data, dict) else data
    except OSError:
        return "none"


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "pause_job"
    C_FN = "cronjobs_pause_job_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        now_epoch = fx.get("_now", 0)
        off = fx.get("_off", 0)
        tz = timezone(timedelta(seconds=off))
        fixed_now = datetime.fromtimestamp(now_epoch, tz=timezone.utc).astimezone(tz)
        mod = self._mod
        saved_now = mod._hermes_now
        saved_store = mod._current_cron_store
        store, jobs_file = _sandbox(mod, fx.get("jobs", []))
        try:
            mod._hermes_now = lambda: fixed_now
            mod._current_cron_store = lambda: store
            try:
                result = self._fn(fx.get("ref"), fx.get("reason"))
            except Exception as exc:
                return _kind_of(exc)
            if result is None:
                return "none"
            return json.dumps(result) + "|" + json.dumps(_stored(jobs_file))
        finally:
            mod._hermes_now = saved_now
            mod._current_cron_store = saved_store

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
