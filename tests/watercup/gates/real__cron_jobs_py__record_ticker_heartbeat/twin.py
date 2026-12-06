"""twin for cron/jobs.py:record_ticker_heartbeat."""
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
    PY_FN = "record_ticker_heartbeat"
    C_FN = "cronjobs_record_ticker_heartbeat"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        store, cron_dir = _sandbox_store(mod)
        saved = mod._current_cron_store
        def shape(name):
            p = cron_dir / name
            if not p.exists():
                return "none"
            fields = p.read_text(encoding="utf-8").split()
            if not fields:
                return "empty"
            try:
                float(fields[0])
                head = "T"
            except ValueError:
                head = fields[0]
            return head + (":P" if len(fields) >= 2 else "")
        try:
            mod._current_cron_store = lambda: store
            self._fn(bool(fx.get("success")))
            return shape("ticker_heartbeat") + "|" + shape("ticker_last_success")
        finally:
            mod._current_cron_store = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
