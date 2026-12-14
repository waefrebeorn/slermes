import json
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

def _kind_of(exc):
    msg = str(exc)
    name = type(exc).__name__
    if "ambiguous" in name.lower() or "is ambiguous" in msg:
        return "raise:ambiguous"
    if "Cannot resume" in msg:
        return "raise:resume-past"
    if "Cannot activate terminal" in msg:
        return "raise:terminal"
    if "is more than" in msg and "in the past" in msg:
        return "raise:past-grace"
    if "grace window" in msg:
        return "raise:past-grace-fill"
    return "raise:unknown:" + name

def _sandbox(mod, jobs):
    tmp = tempfile.mkdtemp(prefix="wc_store_")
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
    PY_FN = "list_jobs"
    C_FN = "cronjobs_list_jobs_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._current_cron_store
        store, _jf = _sandbox(mod, fx.get("jobs", []))
        # list_jobs reads latest_executions()/live_executions() from cron.executions, i.e. the
        # REAL executions sqlite DB under the operator's home -- the twin sandboxes jobs.json but
        # not that store, so the cup carried this box's live cron rows (pid, timestamps, uuid).
        # The fixture decides the answer: stub both lookups to the fixture's maps (empty default).
        import cron.executions as _ex
        _o_latest = getattr(_ex, "latest_executions", None)
        _o_live = getattr(_ex, "live_executions", None)
        _latest = fx.get("latest") or {}
        _live = fx.get("live") or {}
        _ex.latest_executions = lambda ids: {k: v for k, v in _latest.items() if k in ids}
        _ex.live_executions = lambda ids: {k: v for k, v in _live.items() if k in ids}
        try:
            mod._current_cron_store = lambda: store
            result = self._fn(bool(fx.get("include", False)))
            return json.dumps(result)
        finally:
            mod._current_cron_store = saved
            if _o_latest is not None:
                _ex.latest_executions = _o_latest
            if _o_live is not None:
                _ex.live_executions = _o_live

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
