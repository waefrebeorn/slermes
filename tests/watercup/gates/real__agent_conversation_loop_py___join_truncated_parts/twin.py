"""twin for agent/conversation_loop.py:_join_truncated_parts."""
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
    PY_FN = "_join_truncated_parts"
    C_FN = "_join_truncated_parts"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        parts = [tuple(p) for p in (fx.get("parts") or [["hello ", False], ["world", False]])]
        return str(self._fn(parts))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
