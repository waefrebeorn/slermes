"""twin for hermes_cli/gateway.py:has_conflicting_systemd_units."""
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
    PY_FN = "has_conflicting_systemd_units"
    C_FN = "has_conflicting_systemd_units"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod.get_installed_systemd_scopes
        try:
            mod.get_installed_systemd_scopes = lambda: ["user", "system"][:int(fx.get("count") or 0)]
            return "1" if self._fn() else "0"
        finally:
            mod.get_installed_systemd_scopes = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
