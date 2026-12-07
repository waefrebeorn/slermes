"""twin for agent/conversation_compression.py:_stall_source_fingerprint."""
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
    PY_FN = "_stall_source_fingerprint"
    C_FN = "_stall_source_fingerprint"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(model=fx.get("model") or "m1", context_compressor=None)
        return str(self._fn(agent, fx.get("messages") or [], fx.get("approx_tokens")))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
