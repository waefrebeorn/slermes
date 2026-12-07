"""twin for cli.py:_parse_skills_argument."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cli.py"
    PY_FN = "_parse_skills_argument"
    C_FN = "_parse_skills_argument"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return ",".join(str(x) for x in self._fn(fx.get("skills") or "a, b, a"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
