"""twin for cron/jobs.py:get_cron_output_dir."""
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "get_cron_output_dir"
    C_FN = "cronjobs_get_cron_output_dir_core"

    def call(self, inp, inputs, idx=0):
        saved = self._mod._current_cron_store
        self._mod._current_cron_store = lambda: type("S", (), {"output_dir": Path(inp)})()
        try:
            result = self._fn()
        finally:
            self._mod._current_cron_store = saved
        return str(result).replace("\\", "/")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
