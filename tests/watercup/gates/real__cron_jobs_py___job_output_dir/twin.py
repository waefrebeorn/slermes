"""twin for cron/jobs.py:_job_output_dir. Patches the store output_dir."""
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_job_output_dir"
    C_FN = "cronjobs_job_output_dir"

    def call(self, inp, inputs, idx=0):
        saved = self._mod._current_cron_store
        self._mod._current_cron_store = lambda: type("S", (), {"output_dir": Path("cron/output")})()
        try:
            try:
                result = self._fn(inp)
            except ValueError:
                return "raise"
        finally:
            self._mod._current_cron_store = saved
        return str(result).replace("\\", "/")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
