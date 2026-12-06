"""twin for cron/jobs.py:_is_named_profile_path."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_is_named_profile_path"
    C_FN = "cronjobs_pure_is_named_profile_path"

    def call(self, inp, inputs, idx=0):
        from pathlib import Path
        return "1" if self._fn(Path(inp)) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
