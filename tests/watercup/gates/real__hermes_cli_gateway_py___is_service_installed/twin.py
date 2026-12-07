"""twin for hermes_cli/gateway.py:_is_service_installed."""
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
    PY_FN = "_is_service_installed"
    C_FN = "_is_service_installed"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._installed_service_kind
        try:
            mod._installed_service_kind = lambda: fx.get("kind")
            return "1" if self._fn() else "0"
        finally:
            mod._installed_service_kind = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
