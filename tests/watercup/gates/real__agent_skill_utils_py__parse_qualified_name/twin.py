"""twin for agent/skill_utils.py:parse_qualified_name."""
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
    PY_FN = "parse_qualified_name"
    C_FN = "parse_qualified_name"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("name") or "ns:skill")
        return "%s|%s" % (r[0], r[1]) if isinstance(r, tuple) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
