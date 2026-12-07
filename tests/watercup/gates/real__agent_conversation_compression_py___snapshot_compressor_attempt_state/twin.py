"""twin for agent/conversation_compression.py:_snapshot_compressor_attempt_state."""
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
    PY_FN = "_snapshot_compressor_attempt_state"
    C_FN = "_snapshot_compressor_attempt_state"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        comp = types.SimpleNamespace(_previous_summary="prev", compression_count=3, other_field="skip", _summary_failure_cooldown_until=9.5)
        r = self._fn(comp)
        return ",".join(sorted(r.keys()))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
