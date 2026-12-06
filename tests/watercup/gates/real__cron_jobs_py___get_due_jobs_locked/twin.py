"""twin for cron/jobs.py:_get_due_jobs_locked."""
import json
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

import hermes_cli.config as _cfg
import sys as _sys
import types as _types

def _sandbox(mod, jobs):
    tmp = tempfile.mkdtemp(prefix="wc_due_")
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
    PY_FN = "_get_due_jobs_locked"
    C_FN = "cronjobs_get_due_jobs_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        tz = timezone(timedelta(seconds=fx.get("_off", 0)))
        fixed = datetime.fromtimestamp(fx.get("_now", 0), tz=timezone.utc).astimezone(tz)
        store, jobs_file, _cd = _sandbox(mod, fx.get("jobs", []))
        saved_store = mod._current_cron_store
        saved_now = mod._hermes_now
        saved_machine = getattr(mod, "_machine_id", None)
        saved_ttl = mod._oneshot_run_claim_ttl_seconds
        saved_ret = mod._completed_oneshot_retention_days
        saved_cfg = _cfg.load_config
        _saved_sched = _sys.modules.get("cron.scheduler")
        _fake_sched = _types.ModuleType("cron.scheduler")
        _running_set = set(fx.get("_running") or [])
        _fake_sched.is_job_running = lambda jid: jid in _running_set
        _sys.modules["cron.scheduler"] = _fake_sched
        saved_running = None
        try:
            mod._current_cron_store = lambda: store
            mod._hermes_now = lambda: fixed
            mod._machine_id = lambda: fx.get("_machine", "hostX")
            mod._oneshot_run_claim_ttl_seconds = lambda: float(fx.get("_ttl") or 1800)
            mod._completed_oneshot_retention_days = lambda: float(fx.get("_retention", 7))
            _cfg.load_config = lambda: {"cron": {"catch_up_missed": fx.get("_catchup", True)}}
            pass  # running-set stub installed above
            try:
                mod._jobs_lock_state.load_stamp = None
            except Exception:
                pass
            due = self._fn()
            _stored_jobs = _stored(jobs_file)
            for _lst in (due, _stored_jobs):
                if isinstance(_lst, list):
                    for _j in _lst:
                        _ld = _j.get("last_dispatch") if isinstance(_j, dict) else None
                        if isinstance(_ld, dict) and isinstance(_ld.get("lateness_seconds"), float) and float(_ld["lateness_seconds"]).is_integer():
                            _ld["lateness_seconds"] = int(_ld["lateness_seconds"])
            return json.dumps(due) + "|" + json.dumps(_stored_jobs)
        finally:
            mod._current_cron_store = saved_store
            mod._hermes_now = saved_now
            if saved_machine is not None:
                mod._machine_id = saved_machine
            mod._oneshot_run_claim_ttl_seconds = saved_ttl
            mod._completed_oneshot_retention_days = saved_ret
            _cfg.load_config = saved_cfg
            if _saved_sched is None:
                _sys.modules.pop("cron.scheduler", None)
            else:
                _sys.modules["cron.scheduler"] = _saved_sched


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
