"""twin for cron/jobs.py:rearm_oneshot."""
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
    return mod._CronStorePaths(cron_dir, jobs_file, cron_dir / "output"), jobs_file, cron_dir


def _stored(jobs_file):
    try:
        data = json.loads(jobs_file.read_text(encoding="utf-8"))
        return data.get("jobs", []) if isinstance(data, dict) else data
    except OSError:
        return "none"


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "rearm_oneshot"
    C_FN = "cronjobs_rearm_oneshot_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        tz = timezone(timedelta(seconds=fx.get("_off", 0)))
        fixed = datetime.fromtimestamp(fx.get("_now", 0), tz=timezone.utc).astimezone(tz)
        store, jobs_file, _cd = _sandbox(mod, fx.get("jobs", []))
        saved_store = mod._current_cron_store
        saved_now = mod._hermes_now
        saved_ttl = mod._oneshot_run_claim_ttl_seconds
        try:
            mod._current_cron_store = lambda: store
            mod._hermes_now = lambda: fixed
            mod._oneshot_run_claim_ttl_seconds = lambda: float(fx.get("_ttl") or 1800)
            try:
                mod._jobs_lock_state.load_stamp = None
            except Exception:
                pass
            try:
                r = self._fn(fx.get("id"), fx.get("run_at"))
            except Exception as exc:
                msg = str(exc)
                if "one-shot-only" in msg or "re-arm is one-shot-only" in msg:
                    return "raise:rearm-recurring"
                if "live run claim" in msg:
                    return "raise:rearm-claim"
                if "is more than" in msg:
                    return "raise:past-grace"
                return "raise:other"
            if r is None:
                return "none"
            return json.dumps(r) + "|" + json.dumps(_stored(jobs_file))
        finally:
            mod._current_cron_store = saved_store
            mod._hermes_now = saved_now
            mod._oneshot_run_claim_ttl_seconds = saved_ttl

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
