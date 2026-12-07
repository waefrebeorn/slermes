"""twin for agent/lsp/client.py:_diagnostic_key."""
import asyncio
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/lsp/client.py"
    PY_FN = "_diagnostic_key"
    C_FN = "_diagnostic_key"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("diag") or {"message": " m "})
        return "parts:%d" % len(str(r).split("\x00"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
