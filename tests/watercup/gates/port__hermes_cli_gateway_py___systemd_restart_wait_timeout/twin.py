"""twin for hermes_cli/gateway.py:_systemd_restart_wait_timeout."""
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
    PY_FN = "_systemd_restart_wait_timeout"
    C_FN = "gw_systemd_restart_wait_timeout"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._read_systemd_unit_properties
        try:
            mod._read_systemd_unit_properties = lambda system=False, properties=None: dict(fx.get("props") or {})
            r = self._fn(bool(fx.get("system")))
            return str(r)
        finally:
            mod._read_systemd_unit_properties = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
