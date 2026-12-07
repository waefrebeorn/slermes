"""twin for agent/prompt_builder.py:build_memory_guidance."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/prompt_builder.py"
    PY_FN = "build_memory_guidance"
    C_FN = "build_memory_guidance"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("memory_enabled", False), fx.get("profile_enabled", False))
        return "empty" if r == "" else "value:%s" % str(r)[:20]

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
