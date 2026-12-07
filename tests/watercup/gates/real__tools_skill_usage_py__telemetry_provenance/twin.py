"""twin for tools/skill_usage.py:telemetry_provenance."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/skill_usage.py"
    PY_FN = "telemetry_provenance"
    C_FN = "telemetry_provenance"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_hub = getattr(mod, "is_hub_installed", None)
        try:
            if saved_hub is not None:
                mod.is_hub_installed = lambda name: True
            return str(self._fn(fx.get("skill_name") or "s1"))
        finally:
            if saved_hub is not None:
                mod.is_hub_installed = saved_hub

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
