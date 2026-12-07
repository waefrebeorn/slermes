"""twin for tools/skill_usage.py:seed_record_if_missing."""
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
    PY_FN = "seed_record_if_missing"
    C_FN = "seed_record_if_missing"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_elig = getattr(mod, "is_curation_eligible", None)
        try:
            if saved_elig is not None:
                mod.is_curation_eligible = lambda name: False
            r = self._fn(fx.get("skill_name") or "s1")
            return "returned" if r is None else "value"
        finally:
            if saved_elig is not None:
                mod.is_curation_eligible = saved_elig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
