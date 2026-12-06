"""twin for cron/jobs.py:note_fire_forward_failure."""
import json
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

def _sandbox(mod, jobs):
    tmp = tempfile.mkdtemp(prefix="wc_final2_")
    cron_dir = Path(tmp) / "cron"
    cron_dir.mkdir(parents=True, exist_ok=True)
    jobs_file = cron_dir / "jobs.json"
    jobs_file.write_text(json.dumps({"jobs": jobs}), encoding="utf-8")
    return mod._CronStorePaths(cron_dir, jobs_file, cron_dir / "output"), jobs_file, cron_dir


def _stored(jobs_file):
    try:
        data = json.loads(jobs_file.read_text(encoding="utf-8"))
        return data.get("jobs", []) if isinstance(data, dict) else data
    except OSError:
        return "none"


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "note_fire_forward_failure"
    C_FN = "cronjobs_note_fire_forward_failure_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        tz = timezone(timedelta(seconds=fx.get("_off", 0)))
        fixed = datetime.fromtimestamp(fx.get("_now", 0), tz=timezone.utc).astimezone(tz)
        store, jobs_file, _cd = _sandbox(mod, fx.get("jobs", []))
        saved_store = mod._current_cron_store
        saved_now = mod._hermes_now
        try:
            mod._current_cron_store = lambda: store
            mod._hermes_now = lambda: fixed
            r = self._fn(fx.get("id"), fx.get("detail"))
            return ("1" if r else "0") + "|" + json.dumps(_stored(jobs_file))
        finally:
            mod._current_cron_store = saved_store
            mod._hermes_now = saved_now

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
