"""twin for cron/jobs.py:_append_telemetry_record."""
import json
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

def _file_dump(path):
    try:
        return Path(path).read_text(encoding="utf-8")
    except OSError:
        return "none"


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_append_telemetry_record"
    C_FN = "cronjobs_append_telemetry_record_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        tmp = tempfile.mkdtemp(prefix="wc_telem_")
        cron_dir = Path(tmp) / "cron"
        cron_dir.mkdir(parents=True, exist_ok=True)
        store = mod._CronStorePaths(cron_dir, cron_dir / "jobs.json", cron_dir / "output")
        saved = mod._current_cron_store
        recent = list(fx.get("recent", []))
        try:
            mod._current_cron_store = lambda: store
            self._fn(fx.get("filename", "telemetry_test.jsonl"), fx.get("entry"), recent)
            return json.dumps(recent) + "|" + _file_dump(cron_dir / "telemetry_test.jsonl")
        finally:
            mod._current_cron_store = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
