"""twin for cron/jobs.py:_record_timezone_migration_catchup."""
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
    PY_FN = "_record_timezone_migration_catchup"
    C_FN = "cronjobs_record_timezone_migration_catchup_core"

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
        saved_count = mod._timezone_migration_catchups
        saved_recent = mod._timezone_migration_catchups_recent
        state = fx.get("state", {})
        recent = list(state.get("recent", []))
        try:
            mod._current_cron_store = lambda: store
            mod._hermes_now = lambda: fixed
            mod._timezone_migration_catchups = int(state.get("count", 0))
            mod._timezone_migration_catchups_recent = recent
            self._fn(fx.get("job"), datetime.fromisoformat(fx["raw"]), datetime.fromisoformat(fx["norm"]))
            out_state = {"count": mod._timezone_migration_catchups, "recent": list(mod._timezone_migration_catchups_recent)}
            return json.dumps(out_state) + "|" + _file_dump(cron_dir / "timezone_migration_catchups.jsonl")
        finally:
            mod._current_cron_store = saved_store
            mod._hermes_now = saved_now
            mod._timezone_migration_catchups = saved_count
            mod._timezone_migration_catchups_recent = saved_recent

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
