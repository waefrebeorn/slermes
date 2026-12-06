"""twin for cron/jobs.py:claim_dispatch."""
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
    return mod._CronStorePaths(cron_dir, jobs_file, cron_dir / "output"), jobs_file


def _stored(jobs_file):
    try:
        data = json.loads(jobs_file.read_text(encoding="utf-8"))
        return data.get("jobs", []) if isinstance(data, dict) else data
    except OSError:
        return "none"


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "claim_dispatch"
    C_FN = "cronjobs_claim_dispatch_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        store, jobs_file = _sandbox(mod, fx.get("jobs", []))
        saved = mod._current_cron_store
        before = json.loads(json.dumps(fx.get("jobs", [])))
        try:
            mod._current_cron_store = lambda: store
            r = self._fn(fx.get("id"))
            stored = _stored(jobs_file)
            # derive action code from outcome shape
            after_ids = [j.get("id") for j in stored] if isinstance(stored, list) else []
            jid = fx.get("id")
            action = 4
            src = next((j for j in before if j.get("id") == jid), None)
            if src is not None:
                if not r and jid not in after_ids:
                    action = 3
                elif not r:
                    action = 2
                else:
                    after = next((j for j in stored if j.get("id") == jid), None)
                    if after and (after.get("repeat") or {}).get("completed") != (src.get("repeat") or {}).get("completed"):
                        action = 0
                    else:
                        action = 1
            return ("%d:%d|" % (1 if r else 0, action)) + json.dumps(stored)
        finally:
            mod._current_cron_store = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
