"""twin for agent/auxiliary_client.py:_reset_aux_unhealthy_cache."""
import json
import sys
import tempfile
import time as _time_mod
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_reset_aux_unhealthy_cache"
    C_FN = "auxc_reset_aux_unhealthy_cache"

    def call(self, inp, inputs, idx=0):
        mod = self._mod
        saved_until = dict(mod._aux_unhealthy_until)
        saved_reason = dict(mod._aux_unhealthy_reason)
        saved_logged = dict(mod._aux_unhealthy_logged_at)
        try:
            mod._mark_provider_unhealthy("openai", 3600)
            self._fn()
            return "1" if mod._is_provider_unhealthy("openai") else "0"
        finally:
            mod._aux_unhealthy_until.clear(); mod._aux_unhealthy_until.update(saved_until)
            mod._aux_unhealthy_reason.clear(); mod._aux_unhealthy_reason.update(saved_reason)
            mod._aux_unhealthy_logged_at.clear(); mod._aux_unhealthy_logged_at.update(saved_logged)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
