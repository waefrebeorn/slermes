"""twin for agent/auxiliary_client.py:_log_skip_unhealthy."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

import time as _time_mod


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_log_skip_unhealthy"
    C_FN = "auxc_log_skip_unhealthy_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_logged = dict(mod._aux_unhealthy_logged_at)
        saved_t = _time_mod.time
        out = []
        try:
            for step in fx.get("seq") or []:
                _time_mod.time = lambda n=step.get("now"): float(n)
                before = dict(mod._aux_unhealthy_logged_at)
                self._fn(step.get("label") or "", "vision")
                after = mod._aux_unhealthy_logged_at
                _key = mod._unhealthy_cache_key(step.get("label") or "", None)
                out.append("1" if after.get(_key) != before.get(_key) else "0")
            return ",".join(out)
        finally:
            _time_mod.time = saved_t
            mod._aux_unhealthy_logged_at.clear()
            mod._aux_unhealthy_logged_at.update(saved_logged)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
