"""twin for agent/conversation_compression.py:_run."""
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
    PY_FN = "_run"
    C_FN = "_run"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        agent = types.SimpleNamespace(_last_activity_provenance=None, _touch_activity=lambda *a, **kw: None)
        obj = mod._CompressionActivityHeartbeat(agent, interval_seconds=0.1)
        obj._stop.set()
        obj._run()
        return "returned"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
