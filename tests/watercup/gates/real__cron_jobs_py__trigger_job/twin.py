"""twin for cron/jobs.py:trigger_job."""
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
    PY_FN = "trigger_job"
    C_FN = "cronjobs_trigger_job_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        store, jobs_file, _cd = _sandbox(mod, fx.get("jobs", []))
        tz = timezone(timedelta(seconds=fx.get("_off", 0)))
        fixed = datetime.fromtimestamp(fx.get("_now", 0), tz=timezone.utc).astimezone(tz)
        saved_store = mod._current_cron_store
        saved_now = mod._hermes_now
        saved_machine = getattr(mod, "_machine_id", None)
        saved_uuid4 = uuid.uuid4
        try:
            mod._current_cron_store = lambda: store
            mod._hermes_now = lambda: fixed
            mod._machine_id = lambda: fx.get("_machine", "hostX")
            uuid.uuid4 = lambda: uuid.UUID(int=0x1234567890ABCDEF1234567890ABCDEF)
            try:
                mod._jobs_lock_state.load_stamp = None
            except Exception:
                pass
            try:
                r = self._fn(fx.get("id"), fx.get("extra_prompt"))
            except Exception as exc:
                return "raise:terminal" if "terminal" in str(exc) else "raise:other"
            if r is None:
                return "none"
            return json.dumps(r) + "|" + json.dumps(_stored(jobs_file))

        finally:
            mod._current_cron_store = saved_store
            mod._hermes_now = saved_now
            if saved_machine is not None:
                mod._machine_id = saved_machine
            uuid.uuid4 = saved_uuid4


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
