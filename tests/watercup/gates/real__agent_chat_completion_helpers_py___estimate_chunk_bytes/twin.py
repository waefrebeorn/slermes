"""twin for agent/chat_completion_helpers.py:_estimate_chunk_bytes."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/chat_completion_helpers.py"
    PY_FN = "_estimate_chunk_bytes"
    C_FN = "_estimate_chunk_bytes"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(object()))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
