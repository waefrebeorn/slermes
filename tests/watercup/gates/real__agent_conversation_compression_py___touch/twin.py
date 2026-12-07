"""twin for agent/conversation_compression.py:_touch."""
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
    PY_FN = "_touch"
    C_FN = "_touch"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        agent = types.SimpleNamespace(_last_activity_provenance=None, _touch_activity=lambda desc, provenance=None, force_persist=False: calls.append(desc))
        obj = mod._CompressionActivityHeartbeat(agent, interval_seconds=5.0)
        obj._touch("ping")
        return "touched" if calls else "silent"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
