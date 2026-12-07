"""twin for tools/process_registry.py:_redact_process_result."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/process_registry.py"
    PY_FN = "_redact_process_result"
    C_FN = "_redact_process_result"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        result = fx.get("result") or {"command": "echo hi", "output": "hello"}
        r = self._fn(dict(result))
        return str(r.get("output")) if isinstance(r, dict) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
