"""twin for cron/jobs.py:_epoch_file_age."""
import json
import tempfile
import time as _time_mod
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

def _sandbox_store(mod, raw_jobs_file_text=None):
    tmp = tempfile.mkdtemp(prefix="wc_ticker_")
    cron_dir = Path(tmp) / "cron"
    cron_dir.mkdir(parents=True, exist_ok=True)
    jobs_file = cron_dir / "jobs.json"
    if raw_jobs_file_text is not None:
        jobs_file.write_text(raw_jobs_file_text, encoding="utf-8")
    return mod._CronStorePaths(cron_dir, jobs_file, cron_dir / "output"), cron_dir


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_epoch_file_age"
    C_FN = "cronjobs_epoch_file_age_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        store, cron_dir = _sandbox_store(mod)
        if fx.get("content") is not None:
            (cron_dir / "ticker_heartbeat").write_text(fx["content"], encoding="utf-8")
        saved_store = mod._current_cron_store
        saved_time = _time_mod.time
        try:
            mod._current_cron_store = lambda: store
            _time_mod.time = lambda: fx.get("_now", 0)
            r = self._fn("ticker_heartbeat")
            return "none" if r is None else "%g" % r
        finally:
            mod._current_cron_store = saved_store
            _time_mod.time = saved_time

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
