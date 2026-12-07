"""twin for agent/conversation_compression.py:_ensure_compressed_has_user_turn."""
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
    PY_FN = "_ensure_compressed_has_user_turn"
    C_FN = "_ensure_compressed_has_user_turn"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        comp = [dict(m) for m in (fx.get("compressed") or [])]
        r = self._fn([dict(m) for m in (fx.get("original") or [])], comp)
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
