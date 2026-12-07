"""twin for agent/relay_llm.py:_is_cancellation."""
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
    PY_MODULE = "agent/relay_llm.py"
    PY_FN = "_is_cancellation"
    C_FN = "_is_cancellation"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(ValueError(fx.get("message") or "x")))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
