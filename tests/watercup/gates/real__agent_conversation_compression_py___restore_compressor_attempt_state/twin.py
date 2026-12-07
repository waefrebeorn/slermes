"""twin for agent/conversation_compression.py:_restore_compressor_attempt_state."""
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
    PY_FN = "_restore_compressor_attempt_state"
    C_FN = "_restore_compressor_attempt_state"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        comp = types.SimpleNamespace(_compression_attempt_generation=5, _previous_summary="live")
        self._fn(comp, {"_previous_summary": "snap"}, attempt_generation=3)
        return "kept" if comp._previous_summary == "live" else str(comp._previous_summary)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
