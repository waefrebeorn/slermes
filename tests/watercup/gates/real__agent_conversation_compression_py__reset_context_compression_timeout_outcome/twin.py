"""twin for agent/conversation_compression.py:reset_context_compression_timeout_outcome."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_compression.py"
    PY_FN = "reset_context_compression_timeout_outcome"
    C_FN = "reset_context_compression_timeout_outcome"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(_last_compression_timed_out=True)
        self._fn(agent)
        return str(getattr(agent, "_last_compression_timed_out", None))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
