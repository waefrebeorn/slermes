"""twin for cron/jobs.py:_cron_output_keep."""
import json

import hermes_cli.config as _cfg
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_cron_output_keep"
    C_FN = "cron_output_keep_core"

    def call(self, inp, inputs, idx=0):
        fixture_cfg = json.loads(inp)
        saved = _cfg.load_config
        try:
            _cfg.load_config = lambda: fixture_cfg
            return str(self._fn())
        finally:
            _cfg.load_config = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
