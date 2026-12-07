"""twin for hermes_cli/gateway.py:_wsl_systemd_operational."""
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
    PY_FN = "_wsl_systemd_operational"
    C_FN = "_wsl_systemd_operational"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._systemd_operational
        seen = {}
        try:
            mod._systemd_operational = lambda system=False: seen.update(system=system) or bool(fx.get("operational"))
            r = self._fn()
            return "%s|%s" % ("1" if r else "0", seen.get("system"))
        finally:
            mod._systemd_operational = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
