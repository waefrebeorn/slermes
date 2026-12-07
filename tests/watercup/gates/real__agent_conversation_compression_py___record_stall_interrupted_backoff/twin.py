"""twin for agent/conversation_compression.py:_record_stall_interrupted_backoff."""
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
    PY_FN = "_record_stall_interrupted_backoff"
    C_FN = "_record_stall_interrupted_backoff"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod.compression_attempt_stalled
        try:
            mod.compression_attempt_stalled = lambda **kw: False
            agent = types.SimpleNamespace()
            r = self._fn(agent, commit_fence=None, started_at=0.0, messages=[], approx_tokens=0)
            return str(r)
        finally:
            mod.compression_attempt_stalled = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
