"""twin for cron/jobs.py:record_ticker_error."""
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
    PY_FN = "record_ticker_error"
    C_FN = "cronjobs_record_ticker_error_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        store, cron_dir = _sandbox_store(mod)
        saved = mod._current_cron_store
        try:
            mod._current_cron_store = lambda: store
            self._fn(fx.get("message", ""))
            raw = (cron_dir / "ticker_last_error").read_text(encoding="utf-8")
            return "T" + raw[raw.index(chr(10)):]
        finally:
            mod._current_cron_store = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
