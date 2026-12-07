"""twin for agent/skill_utils.py:normalize_skill_lookup_name."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/skill_utils.py"
    PY_FN = "normalize_skill_lookup_name"
    C_FN = "normalize_skill_lookup_name"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("identifier") or "  my-skill  "))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
