"""twin for hermes_cli/gateway.py:get_service_name."""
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
    PY_FN = "get_service_name"
    C_FN = "get_service_name"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._profile_suffix
        try:
            mod._profile_suffix = lambda: fx.get("suffix")
            return self._fn()
        finally:
            mod._profile_suffix = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
