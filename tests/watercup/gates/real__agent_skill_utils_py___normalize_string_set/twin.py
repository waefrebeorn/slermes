"""twin for agent/skill_utils.py:_normalize_string_set."""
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
    PY_FN = "_normalize_string_set"
    C_FN = "_normalize_string_set"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("values") or [" a ", "", "b"])
        return ",".join(sorted(r)) if isinstance(r, (set, frozenset, list)) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
