"""twin for agent/conversation_compression.py:context_compression_timed_out."""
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
    PY_FN = "context_compression_timed_out"
    C_FN = "context_compression_timed_out"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace()
        if fx.get("primed"):
            agent._last_compression_timed_out = True
        return str(self._fn(agent))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
