"""twin for cron/jobs.py:_set_alert_flag."""
import json
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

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
    PY_FN = "_set_alert_flag"
    C_FN = "cronjobs_set_alert_flag_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._current_cron_store
        store, jobs_file = _sandbox(mod, fx.get("jobs", []))
        try:
            mod._current_cron_store = lambda: store
            prior = self._fn(fx.get("id"), fx.get("field"), bool(fx.get("value")))
            return ("1" if prior else "0") + "|" + json.dumps(_stored(jobs_file))
        finally:
            mod._current_cron_store = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
