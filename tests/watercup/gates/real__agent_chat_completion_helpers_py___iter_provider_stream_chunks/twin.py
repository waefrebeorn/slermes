"""twin for agent/chat_completion_helpers.py:_iter_provider_stream_chunks."""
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
    PY_FN = "_iter_provider_stream_chunks"
    C_FN = "_iter_provider_stream_chunks"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        items = list(self._fn(fx.get("stream") or [1, 2]))
        return str(len(items))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
