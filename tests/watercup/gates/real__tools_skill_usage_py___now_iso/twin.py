"""twin for tools/skill_usage.py:_now_iso."""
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
    PY_FN = "_now_iso"
    C_FN = "_now_iso"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = str(self._fn())
        return "iso" if "T" in r and ("+" in r or r.endswith("Z")) else "other:%s" % r[:20]

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
