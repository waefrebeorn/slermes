"""twin for agent/conversation_compression.py:_claim_compressor_attempt."""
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
    PY_FN = "_claim_compressor_attempt"
    C_FN = "_claim_compressor_attempt"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        comp = types.SimpleNamespace(_compression_attempt_generation=int(fx.get("before") or 0))
        r = self._fn(comp)
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
