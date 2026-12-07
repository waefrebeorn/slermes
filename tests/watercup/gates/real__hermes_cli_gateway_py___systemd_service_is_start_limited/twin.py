"""twin for hermes_cli/gateway.py:_systemd_service_is_start_limited."""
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
    PY_FN = "_systemd_service_is_start_limited"
    C_FN = "_systemd_service_is_start_limited"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_read = mod._read_systemd_unit_properties
        saved_lim = mod._systemd_unit_is_start_limited
        seen = {}
        try:
            mod._read_systemd_unit_properties = lambda system=False: seen.update(system=system) or dict(fx.get("props") or {})
            mod._systemd_unit_is_start_limited = lambda props: bool(fx.get("limited"))
            r = self._fn(system=bool(fx.get("system")))
            return "%s|%s" % (r, seen.get("system"))
        finally:
            mod._read_systemd_unit_properties = saved_read
            mod._systemd_unit_is_start_limited = saved_lim

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
