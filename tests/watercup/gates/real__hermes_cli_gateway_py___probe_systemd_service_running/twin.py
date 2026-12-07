"""twin for hermes_cli/gateway.py:_probe_systemd_service_running."""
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
    PY_FN = "_probe_systemd_service_running"
    C_FN = "_probe_systemd_service_running"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_sel = mod._select_systemd_scope
        saved_act = mod._systemd_unit_is_active
        seen = {}
        try:
            mod._select_systemd_scope = lambda system=False: fx.get("selected")
            mod._systemd_unit_is_active = lambda system=False: seen.update(arg=system) or bool(fx.get("active"))
            r = self._fn(bool(fx.get("system")))
            return "%s|%s" % (r[0], r[1])
        finally:
            mod._select_systemd_scope = saved_sel
            mod._systemd_unit_is_active = saved_act

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
