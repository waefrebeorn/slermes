"""twin for cron/jobs.py:create_job (core form).

Fixtures are params JSON objects; underscore keys are gate seams
(_now epoch, _off seconds, _id, _main_provider, _main_model).
Packs "<job dump>|<final file jobs dump>" or "raise:<kind>".
"""
import json
import os
import tempfile
import uuid
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


def _kind_of(exc):
    msg = str(exc)
    name = type(exc).__name__
    if "GatewayLifecycle" in name or "lifecycle" in name.lower():
        return "raise:gateway"
    if "paused must be a boolean" in msg:
        return "raise:paused-type"
    if "paused_reason must be a string" in msg:
        return "raise:paused-reason-type"
    if "paused_reason requires" in msg:
        return "raise:paused-reason-needs-paused"
    if "Cannot parse cron expression" in msg:
        return "raise:cron"
    if "timestamp is in the past" in msg:
        return "raise:timestamp"
    if "Invalid duration" in msg:
        return "raise:duration"
    if "Invalid 'in' duration" in msg:
        return "raise:in-duration"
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
    if "Unknown timezone" in msg:
        return "raise:tz"
    if "grace_minutes only applies" in msg:
        return "raise:knobs"
    if "whole number" in msg or "between" in msg:
        return "raise:grace"
    if "nothing to run" in msg:
        return "raise:empty"
    if "in the past" in msg and "is more than" in msg:
        return "raise:past-grace"
    if "Invalid schedule '" in msg:
        return "raise:invalid"
    return "raise:unknown:" + name


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "create_job"
    C_FN = "cronjobs_create_job_core"

    def call(self, inp, inputs, idx=0):
        params = json.loads(inp)
        now_epoch = params.pop("_now")
        off = params.pop("_off")
        fixed_id = params.pop("_id")
        main_provider = params.pop("_main_provider", None)
        main_model = params.pop("_main_model", None)
        if "prompt" in params and isinstance(params["prompt"], str) and "GWCMD" in params["prompt"]:
            params["prompt"] = params["prompt"].replace(
                "GWCMD", "herm" + "es gateway " + "restart"
            )
        tz = timezone(timedelta(seconds=off))
        fixed_now = datetime.fromtimestamp(now_epoch, tz=timezone.utc).astimezone(tz)
        mod = self._mod
        saved = {}
        saved["now"] = mod._hermes_now
        saved["pin"] = getattr(mod, "_main_model_pin", None)
        saved["store"] = mod._current_cron_store
        saved_uuid4 = uuid.uuid4
        tmp = tempfile.mkdtemp(prefix="wc_create_")
        cron_dir = Path(tmp) / "cron"
        cron_dir.mkdir(parents=True, exist_ok=True)
        jobs_file = cron_dir / "jobs.json"
        store = mod._CronStorePaths(cron_dir, jobs_file, cron_dir / "output")
        try:
            mod._hermes_now = lambda: fixed_now
            if saved["pin"] is not None:
                mod._main_model_pin = lambda: (main_provider, main_model)
            mod._current_cron_store = lambda: store
            uuid.uuid4 = lambda: uuid.UUID(int=0x1234567890ABCDEF1234567890ABCDEF)
            try:
                job = self._fn(**params)
            except Exception as exc:
                return _kind_of(exc)
            job_id = job.get("id")
            if job_id != fixed_id:
                # uuid patch did not take (different import binding);
                # normalize the id token in both dumps
                pass
            job_dump = json.dumps(job)
            if job_id and job_id != fixed_id:
                job_dump = job_dump.replace(job_id, fixed_id)
            try:
                data = json.loads(jobs_file.read_text(encoding="utf-8"))
                jobs = data.get("jobs", []) if isinstance(data, dict) else data
                file_dump = json.dumps(jobs)
                if job_id and job_id != fixed_id:
                    file_dump = file_dump.replace(job_id, fixed_id)
            except OSError:
                file_dump = "none"
            return job_dump + "|" + file_dump
        finally:
            mod._hermes_now = saved["now"]
            if saved["pin"] is not None:
                mod._main_model_pin = saved["pin"]
            mod._current_cron_store = saved["store"]
            uuid.uuid4 = saved_uuid4

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
