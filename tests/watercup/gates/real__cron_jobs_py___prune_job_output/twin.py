"""twin for cron/jobs.py:_prune_job_output. Sandbox dir fixtures."""
import os
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_prune_job_output"
    C_FN = "cronjobs_prune_job_output"
    _SANDBOX = Path(__file__).resolve().parents[2] / "build" / "_cwd" / (Path(__file__).resolve().parent.name + "_twin")

    def call(self, inp, inputs, idx=0):
        self._SANDBOX.mkdir(parents=True, exist_ok=True)
        prev = os.getcwd()
        os.chdir(self._SANDBOX)
        try:
            out = Path("out")
            out.mkdir(exist_ok=True)
            for f in out.iterdir():
                if f.is_file():
                    f.unlink()
            keep_s, _, names_s = inp.partition(":")
            keep = int(keep_s)
            if names_s:
                for nm in names_s.split(","):
                    (out / nm).write_text("x", encoding="utf-8")
            deleted = self._fn(out, keep)
            remaining = ",".join(sorted(f.name for f in out.iterdir() if f.is_file()))
            return "%d|%s" % (deleted, remaining)
        finally:
            os.chdir(prev)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
