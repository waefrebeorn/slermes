"""twin for cron/jobs.py:mark_job_run."""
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

import cron.scheduler_authority as _sa


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "mark_job_run"
    C_FN = "cronjobs_mark_job_run_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        tz = timezone(timedelta(seconds=fx.get("_off", 0)))
        fixed = datetime.fromtimestamp(fx.get("_now", 0), tz=timezone.utc).astimezone(tz)
        store, jobs_file, _cd = _sandbox(mod, fx.get("jobs", []))
        saved_store = mod._current_cron_store
        saved_now = mod._hermes_now
        saved_replay = _sa.replayable_completions
        try:
            mod._current_cron_store = lambda: store
            mod._hermes_now = lambda: fixed
            _sa.replayable_completions = lambda _jid, _comps: list(fx.get("_replayable") or [])
            try:
                mod._jobs_lock_state.load_stamp = None
            except Exception:
                pass
            r = self._fn(fx.get("id"), bool(fx.get("success")),
                         error=fx.get("error"), delivery_error=fx.get("delivery_error"),
                         status=fx.get("status"), expected_fire_owner=fx.get("expected_owner"),
                         execution_id=fx.get("execution_id"), ladder_rung=bool(fx.get("ladder_rung")))
            return ("1" if r else "0") + "|" + json.dumps(_stored(jobs_file))
        finally:
            mod._current_cron_store = saved_store
            mod._hermes_now = saved_now
            _sa.replayable_completions = saved_replay

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
