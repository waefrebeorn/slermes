"""twin for agent/conversation_compression.py:_compressor_attempt_is_current."""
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
    PY_FN = "_compressor_attempt_is_current"
    C_FN = "_compressor_attempt_is_current"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        comp = types.SimpleNamespace(_compression_attempt_generation=int(fx.get("current") or 0))
        return str(self._fn(comp, int(fx.get("generation") or 0)))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
