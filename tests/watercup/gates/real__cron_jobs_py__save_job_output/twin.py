"""twin for cron/jobs.py:save_job_output."""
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

import hermes_cli.config as _cfg


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "save_job_output"
    C_FN = "cronjobs_save_job_output_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        tz = timezone(timedelta(seconds=fx.get("_off", 0)))
        fixed = datetime.fromtimestamp(fx.get("_now", 0), tz=timezone.utc).astimezone(tz)
        store, jobs_file, cron_dir = _sandbox(mod, [])
        out_dir = cron_dir / "output" / "j1"
        out_dir.mkdir(parents=True, exist_ok=True)
        for nm in fx.get("existing", []):
            (out_dir / nm).write_text("old", encoding="utf-8")
        saved_store = mod._current_cron_store
        saved_now = mod._hermes_now
        saved_cfg = _cfg.load_config
        try:
            mod._current_cron_store = lambda: store
            mod._hermes_now = lambda: fixed
            _cfg.load_config = lambda: {"cron": {"output_retention": fx.get("keep", 50)}}
            rel = self._fn("j1", fx.get("output", ""))
            rel_s = str(rel).replace(str(cron_dir), "").lstrip("/\\").replace("\\", "/")
            names = sorted(p.name for p in out_dir.glob("*.md"))
            content = (cron_dir / rel_s).read_text(encoding="utf-8") if rel else "none"
            return rel_s + "|" + json.dumps(names) + "|" + content
        finally:
            mod._current_cron_store = saved_store
            mod._hermes_now = saved_now
            _cfg.load_config = saved_cfg

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
