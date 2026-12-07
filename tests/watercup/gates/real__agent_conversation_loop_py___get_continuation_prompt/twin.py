"""twin for agent/conversation_loop.py:_get_continuation_prompt."""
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
    PY_FN = "_get_continuation_prompt"
    C_FN = "_get_continuation_prompt"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(bool(fx.get("is_partial_stub", False)), fx.get("dropped_tools"))
        return str(r)[:20]

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
