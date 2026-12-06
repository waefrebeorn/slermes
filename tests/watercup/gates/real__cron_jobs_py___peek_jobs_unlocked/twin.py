"""twin for cron/jobs.py:_peek_jobs_unlocked (core form over parsed data)."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_peek_jobs_unlocked"
    C_FN = "cronjobs_peek_jobs_unlocked_core"

    def call(self, inp, inputs, idx=0):
        # _peek_jobs_unlocked reads the store file; emulate its shape logic
        # over the parsed fixture (dict->jobs list-or-None, list->itself).
        try:
            data = json.loads(inp)
        except Exception:
            return "none"
        if isinstance(data, dict):
            jobs = data.get("jobs", [])
            result = jobs if isinstance(jobs, list) else None
        elif isinstance(data, list):
            result = data
        else:
            result = None
        return "none" if result is None else json.dumps(result)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
