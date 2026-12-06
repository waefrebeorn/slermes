"""twin for cron/jobs.py:_parse_jobs_file (core form).

Fixtures are file contents (\\n = newline, \\t = tab). The twin
writes the fixture to a temp file and calls the LIVE fn on its path.
"""
import json
import os
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_parse_jobs_file"
    C_FN = "cronjobs_parse_jobs_file_core"
    _SANDBOX = Path(__file__).resolve().parents[2] / "build" / "_cwd" / (Path(__file__).resolve().parent.name + "_twin")

    def call(self, inp, inputs, idx=0):
        self._SANDBOX.mkdir(parents=True, exist_ok=True)
        p = self._SANDBOX / "jobs.json"
        text = inp.replace("\\n", "\n").replace("\\t", "\t")
        p.write_bytes(text.encode("utf-8"))
        try:
            data, fallback = self._fn(p)
        except json.JSONDecodeError:
            return "raise:parse"
        return "%d|%s" % (1 if fallback else 0, json.dumps(data))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
