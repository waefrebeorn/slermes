"""twin for cron/jobs.py:_record_persisted_error_recovery."""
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
    PY_FN = "_record_persisted_error_recovery"
    C_FN = "cronjobs_record_persisted_error_recovery_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        tz = timezone(timedelta(seconds=fx.get("_off", 0)))
        fixed = datetime.fromtimestamp(fx.get("_now", 0), tz=timezone.utc).astimezone(tz)
        tmp = tempfile.mkdtemp(prefix="wc_telem_")
        cron_dir = Path(tmp) / "cron"
        cron_dir.mkdir(parents=True, exist_ok=True)
        store = mod._CronStorePaths(cron_dir, cron_dir / "jobs.json", cron_dir / "output")
        saved_store = mod._current_cron_store
        saved_now = mod._hermes_now
        saved_count = mod._persisted_error_recoveries
        saved_recent = mod._persisted_error_recoveries_recent
        state = fx.get("state", {})
        recent = list(state.get("recent", []))
        try:
            mod._current_cron_store = lambda: store
            mod._hermes_now = lambda: fixed
            mod._persisted_error_recoveries = int(state.get("count", 0))
            mod._persisted_error_recoveries_recent = recent
            self._fn(fx.get("job"), fx.get("prev"))
            out_state = {"count": mod._persisted_error_recoveries, "recent": list(mod._persisted_error_recoveries_recent)}
            return json.dumps(out_state) + "|" + _file_dump(cron_dir / "persisted_error_recoveries.jsonl")
        finally:
            mod._current_cron_store = saved_store
            mod._hermes_now = saved_now
            mod._persisted_error_recoveries = saved_count
            mod._persisted_error_recoveries_recent = saved_recent

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
