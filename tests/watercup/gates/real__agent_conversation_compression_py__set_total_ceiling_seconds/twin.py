"""twin for agent/conversation_compression.py:set_total_ceiling_seconds."""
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
    PY_FN = "set_total_ceiling_seconds"
    C_FN = "set_total_ceiling_seconds"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        fence = mod.CompressionCommitFence()
        import time as _time
        fence.set_total_ceiling_seconds(float(fx.get("seconds") or 30))
        return "armed" if fence._deadline is not None and fence._deadline > _time.monotonic() else "unarmed"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
