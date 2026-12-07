"""twin for agent/moa_loop.py:_attach_reference_guidance."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/moa_loop.py"
    PY_FN = "_attach_reference_guidance"
    C_FN = "_attach_reference_guidance"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        messages = []
        r = self._fn(messages, fx.get("guidance") or "G")
        return "count:%d" % len(messages)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
