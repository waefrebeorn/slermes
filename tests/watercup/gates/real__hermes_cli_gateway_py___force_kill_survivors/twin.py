"""twin for hermes_cli/gateway.py:_force_kill_survivors."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway.py"
    PY_FN = "_force_kill_survivors"
    C_FN = "_force_kill_survivors"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        def _kill(pid, sig):
            calls.append("%s:%s" % (pid, sig))
        saved_warn = mod.logger.warning
        try:
            mod.logger.warning = lambda *a, **kw: None
            self._fn(list(fx.get("survivors") or []), kill=_kill)
            return ",".join(calls)
        finally:
            mod.logger.warning = saved_warn

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
