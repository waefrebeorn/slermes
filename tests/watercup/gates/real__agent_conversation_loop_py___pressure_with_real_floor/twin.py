"""twin for agent/conversation_loop.py:_pressure_with_real_floor."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_loop.py"
    PY_FN = "_pressure_with_real_floor"
    C_FN = "_pressure_with_real_floor"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        compressor = types.SimpleNamespace(anchored_context_tokens=None, last_real_prompt_tokens=fx.get("last_real") or 500)
        return str(self._fn(compressor, int(fx.get("rough_tokens") or 100)))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
