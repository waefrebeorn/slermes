"""twin for tools/registry.py:tool_result."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/registry.py"
    PY_FN = "tool_result"
    C_FN = "tool_result"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("content") or "ok-content")
        try:
            d = json.loads(r)
            return "content:%s" % (d if isinstance(d, str) else (d.get("content") or d.get("result") or ""))
        except Exception:
            return "raw:%s" % str(r)[:40]

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
