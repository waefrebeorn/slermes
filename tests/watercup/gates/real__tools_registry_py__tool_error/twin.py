"""twin for tools/registry.py:tool_error."""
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
    PY_FN = "tool_error"
    C_FN = "tool_error"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("message") or "boom-msg")
        try:
            d = json.loads(r)
            return "err:%s" % (d.get("error") or "")
        except Exception:
            return "raw:%s" % str(r)[:40]

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
