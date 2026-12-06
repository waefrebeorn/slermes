import json
from datetime import datetime, timezone

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_claim_is_live"
    C_FN = "cronjobs_claim_is_live"

    def call(self, inp, inputs, idx=0):
        claim_s, now_s, ttl_s = inp.rsplit("|", 2)
        claim = json.loads(claim_s)
        now = datetime.fromtimestamp(int(now_s), tz=timezone.utc)
        return "1" if self._fn(claim, now, float(ttl_s)) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
