"""twin for hermes_cli/gateway.py:_hermes_home_from_systemd_unit_file."""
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
    PY_FN = "_hermes_home_from_systemd_unit_file"
    C_FN = "_hermes_home_from_systemd_unit_file"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_path = mod.get_systemd_unit_path
        saved_pinned = mod._hermes_home_pinned_by_unit
        seen = {}
        try:
            mod.get_systemd_unit_path = lambda system=False: seen.update(system=system) or Path("/unit/hermes-gateway.service")
            mod._hermes_home_pinned_by_unit = lambda p: fx.get("pinned")
            r = self._fn(system=bool(fx.get("system")))
            return "%s|%s" % (r if r else "none", seen.get("system"))
        finally:
            mod.get_systemd_unit_path = saved_path
            mod._hermes_home_pinned_by_unit = saved_pinned

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
