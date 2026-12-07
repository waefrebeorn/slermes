"""twin for agent/conversation_compression.py:compression_attempt_stalled."""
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
    PY_FN = "compression_attempt_stalled"
    C_FN = "compression_attempt_stalled"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import time as _time
        started = _time.monotonic() - (10000.0 if fx.get("old") else 0.0)
        return str(self._fn(commit_fence=None, started_at=started, idle_timeout_seconds=60.0))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
