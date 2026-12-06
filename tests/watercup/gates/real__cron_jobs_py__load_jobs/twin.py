"""twin for cron/jobs.py:load_jobs (core form: parse + shape repair).

Fixtures are file contents; pack the returned jobs dump or raise kind.
The repair persist side effect is not cupped (documented).
"""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_parse_jobs_file"
    C_FN = "cronjobs_load_jobs_core"

    def call(self, inp, inputs, idx=0):
        # mirror load_jobs shape handling over _parse_jobs_file output
        import tempfile
        from pathlib import Path
        with tempfile.TemporaryDirectory() as td:
            p = Path(td) / "jobs.json"
            p.write_text(inp, encoding="utf-8")
            try:
                data, _fb = self._fn(p)
            except json.JSONDecodeError:
                return "raise:parse"
        try:
            return json.dumps(self._shape(data))
        except RuntimeError:
            return "raise:corrupt"

    def _shape(self, data):
        # replicate load_jobs' shape/repair normalization (no persist)
        if isinstance(data, dict):
            jobs = data.get("jobs", [])
            if isinstance(jobs, dict):
                jobs = [{**v, "id": v.get("id") or k} for k, v in jobs.items() if isinstance(v, dict)]
            elif not isinstance(jobs, list):
                jobs = []
        elif isinstance(data, list):
            jobs = data
        else:
            raise RuntimeError("corrupt")
        jobs = [j for j in jobs if isinstance(j, dict)]
        for job in jobs:
            rep = job.get("repeat")
            if isinstance(rep, dict) and "completed" in rep and (type(rep["completed"]) is not int or rep["completed"] < 0):
                try:
                    rep["completed"] = max(int(rep["completed"]), 0)
                except Exception:
                    rep["completed"] = 0
        return jobs

    def norm(self, c, result):
        # corrupt shape raises RuntimeError in _shape -> driver error pack;
        # normalize to the harness token
        if isinstance(result, str) and result.startswith("raise:"):
            c.valstr(result)
        else:
            c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
