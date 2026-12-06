"""twin for agent/auxiliary_client.py:_is_provider_unhealthy."""
import json
import sys
import tempfile
import time as _time_mod
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_is_provider_unhealthy"
    C_FN = "auxc_is_provider_unhealthy"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_until = dict(mod._aux_unhealthy_until)
        saved_reason = dict(mod._aux_unhealthy_reason)
        saved_logged = dict(mod._aux_unhealthy_logged_at)
        saved_t = _time_mod.time
        try:
            _time_mod.time = lambda: 1767225600.0
            if fx.get("ttl") is not None:
                mod._mark_provider_unhealthy(fx.get("label"), fx.get("ttl"))
            return "1" if self._fn(fx.get("label")) else "0"
        finally:
            _time_mod.time = saved_t
            mod._aux_unhealthy_until.clear(); mod._aux_unhealthy_until.update(saved_until)
            mod._aux_unhealthy_reason.clear(); mod._aux_unhealthy_reason.update(saved_reason)
            mod._aux_unhealthy_logged_at.clear(); mod._aux_unhealthy_logged_at.update(saved_logged)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
