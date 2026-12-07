"""twin for agent/memory_manager.py:_strip_skill_scaffolding."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/memory_manager.py"
    PY_FN = "_strip_skill_scaffolding"
    C_FN = "_strip_skill_scaffolding"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = self._fn(fx.get("text") or "hello")
            return str(r)[:40]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
