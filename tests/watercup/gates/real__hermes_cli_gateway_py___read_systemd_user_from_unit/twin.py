"""twin for hermes_cli/gateway.py:_read_systemd_user_from_unit."""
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
    PY_FN = "_read_systemd_user_from_unit"
    C_FN = "_read_systemd_user_from_unit"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile
        td = Path(tempfile.mkdtemp())
        unit = td / "hermes-gateway.service"
        if fx.get("file_exists"):
            unit.write_text(fx.get("content") or "", encoding="utf-8")
        r = self._fn(unit)
        return r if r else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
