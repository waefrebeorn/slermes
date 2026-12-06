"""twin for cron/jobs.py:_jobs_file_stamp. Size-only pack (mtime/ino are
per-file identity and cannot be cupped across sides)."""
import os
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_jobs_file_stamp"
    C_FN = "cronjobs_jobs_file_stamp"
    _SANDBOX = Path(__file__).resolve().parents[2] / "build" / "_cwd" / (Path(__file__).resolve().parent.name + "_twin")

    def call(self, inp, inputs, idx=0):
        self._SANDBOX.mkdir(parents=True, exist_ok=True)
        prev = os.getcwd()
        os.chdir(self._SANDBOX)
        try:
            cron = Path("cron")
            cron.mkdir(exist_ok=True)
            target = cron / "jobs.json"
            try:
                target.unlink()
            except OSError:
                pass
            if inp != "MISSING":
                target.write_text(inp, encoding="utf-8")
            result = self._fn(target)
            if result is None:
                return "none"
            return "size:%d" % result[1]
        finally:
            os.chdir(prev)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
