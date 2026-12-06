"""twin for cron/jobs.py:_claim_is_live."""
import json
from datetime import datetime, timezone

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_claim_is_live"
    C_FN = "cronjobs_claim_is_live"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        now = datetime.fromtimestamp(fx["now"], tz=timezone.utc)
        return "1" if self._fn(fx.get("claim"), now, fx.get("ttl")) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
