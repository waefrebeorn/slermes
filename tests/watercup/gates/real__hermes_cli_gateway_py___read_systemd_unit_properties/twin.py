"""twin for hermes_cli/gateway.py:_read_systemd_unit_properties."""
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
    PY_FN = "_read_systemd_unit_properties"
    C_FN = "_read_systemd_unit_properties"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._systemctl_show
        seen = {}
        try:
            def _fake(properties, system=False):
                seen.update(properties=list(properties), system=system)
                return dict(fx.get("props") or {})
            mod._systemctl_show = _fake
            r = self._fn(system=bool(fx.get("system")))
            return "|".join("%s=%s" % (k, v) for k, v in r.items())
        finally:
            mod._systemctl_show = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
