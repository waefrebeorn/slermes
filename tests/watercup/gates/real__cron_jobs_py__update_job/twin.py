"""twin for cron/jobs.py:update_job (core form over a sandbox store).

Fixtures {"jobs":[...],"id":..,"updates":{..},"_now":..,"_off":..,
"_main_provider":..,"_main_model":..}; packs "<result>|<stored jobs
from file>" or "raise:<kind>" / "none".
"""
import json
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


def _kind_of(exc):
    msg = str(exc)
    name = type(exc).__name__
    if "cannot be updated" in msg:
        return "raise:immutable"
    if "Cannot activate terminal" in msg:
        return "raise:terminal"
    if "grace window" in msg:
        return "raise:past-grace-fill"
    if "is more than" in msg and "in the past" in msg:
        return "raise:past-grace"
    if "Cannot parse cron expression" in msg:
        return "raise:cron"
    if "timestamp is in the past" in msg:
        return "raise:timestamp"
    if "Invalid duration" in msg:
        return "raise:duration"
    if "Invalid 'in' duration" in msg:
        return "raise:in-duration"
    if "Invalid schedule '" in msg:
        return "raise:invalid"
    if "Invalid repeat value" in msg:
        return "raise:repeat"
    if "must be an absolute path" in msg:
        return "raise:workdir-abs"
    if "does not exist" in msg:
        return "raise:workdir-missing"
    if "is not a directory" in msg:
        return "raise:workdir-notdir"
    if "Invalid reasoning_effort" in msg:
        return "raise:reasoning"
    if "mutually exclusive" in msg or "cannot be combined" in msg or "script is required" in msg.lower() or "command line" in msg.lower():
        return "raise:mode"
    if "Unknown timezone" in msg or "timezone" in msg.lower():
        return "raise:tz"
    if "grace_minutes only applies" in msg:
        return "raise:knobs"
    if "whole number" in msg or "between" in msg:
        return "raise:grace"
    if "nothing to run" in msg:
        return "raise:empty"
    if "toolsets" in msg.lower():
        return "raise:toolsets"
    if "catch_up must" in msg:
        return "raise:catch-up"
    return "raise:unknown:" + name


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "update_job"
    C_FN = "cronjobs_update_job_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        jobs = fx.get("jobs", [])
        job_id = fx.get("id")
        updates = fx.get("updates", {})
        now_epoch = fx.get("_now", 0)
        off = fx.get("_off", 0)
        mp = fx.get("_main_provider")
        mm = fx.get("_main_model")
        tz = timezone(timedelta(seconds=off))
        fixed_now = datetime.fromtimestamp(now_epoch, tz=timezone.utc).astimezone(tz)
        mod = self._mod
        saved_now = mod._hermes_now
        saved_pin = getattr(mod, "_main_model_pin", None)
        saved_store = mod._current_cron_store
        tmp = tempfile.mkdtemp(prefix="wc_update_")
        cron_dir = Path(tmp) / "cron"
        cron_dir.mkdir(parents=True, exist_ok=True)
        jobs_file = cron_dir / "jobs.json"
        jobs_file.write_text(json.dumps({"jobs": jobs}), encoding="utf-8")
        store = mod._CronStorePaths(cron_dir, jobs_file, cron_dir / "output")
        try:
            mod._hermes_now = lambda: fixed_now
            if saved_pin is not None:
                mod._main_model_pin = lambda: (mp, mm)
            mod._current_cron_store = lambda: store
            try:
                result = self._fn(job_id, updates)
            except Exception as exc:
                return _kind_of(exc)
            if result is None:
                return "none"
            try:
                data = json.loads(jobs_file.read_text(encoding="utf-8"))
                stored = data.get("jobs", []) if isinstance(data, dict) else data
            except OSError:
                stored = "none"
            return json.dumps(result) + "|" + json.dumps(stored)
        finally:
            mod._hermes_now = saved_now
            if saved_pin is not None:
                mod._main_model_pin = saved_pin
            mod._current_cron_store = saved_store

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
