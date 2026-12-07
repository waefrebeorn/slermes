"""twin for agent/prompt_builder.py:execution_guidance_text."""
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
    PY_FN = "execution_guidance_text"
    C_FN = "execution_guidance_text"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(set())
        return str(r[:4]) if isinstance(r, str) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
