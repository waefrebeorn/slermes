"""twin for agent/conversation_compression.py:replay_compression_warning."""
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
    PY_FN = "replay_compression_warning"
    C_FN = "replay_compression_warning"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        calls = []
        agent = types.SimpleNamespace(_compression_warning=fx.get("warning"), status_callback=lambda *a: calls.append(a[0]))
        self._fn(agent)
        return ",".join(calls) if calls else "silent"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
