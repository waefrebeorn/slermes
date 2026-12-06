"""twin for cron/jobs.py:clear_preflight_alerted."""
import json
import tempfile
import uuid
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

def _sandbox(mod, jobs):
    tmp = tempfile.mkdtemp(prefix="wc_final_")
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
    PY_FN = "clear_preflight_alerted"
    C_FN = "cronjobs_set_alert_flag_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        store, jobs_file = _sandbox(mod, fx.get("jobs", []))
        saved = mod._current_cron_store
        try:
            mod._current_cron_store = lambda: store
            r = self._fn(fx.get("id"))
            _pre = next((j for j in fx.get("jobs", []) if j.get("id") == fx.get("id")), {})
            prior = "1" if _pre.get("preflight_alerted") else "0"
            return prior + "|" + json.dumps(_stored(jobs_file))
        finally:
            mod._current_cron_store = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
