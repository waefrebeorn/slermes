"""twin for hermes_cli/gateway.py:__str__."""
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
    PY_FN = "__str__"
    C_FN = "__str__"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        e = mod.SystemScopeRequiresRootError(fx.get("message") or "", fx.get("action") or "")
        return str(e)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
