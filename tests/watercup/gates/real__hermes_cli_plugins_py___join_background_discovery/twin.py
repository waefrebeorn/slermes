"""twin for hermes_cli/plugins.py:_join_background_discovery."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins.py"
    PY_FN = "_join_background_discovery"
    C_FN = "_join_background_discovery"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_t = getattr(mod, "_background_discovery_thread", None)
        try:
            mod._background_discovery_thread = None
            return str(self._fn(0.1))
        finally:
            mod._background_discovery_thread = saved_t

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
