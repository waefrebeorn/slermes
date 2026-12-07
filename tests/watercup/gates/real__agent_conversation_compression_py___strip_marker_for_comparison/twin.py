"""twin for agent/conversation_compression.py:_strip_marker_for_comparison."""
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
    PY_FN = "_strip_marker_for_comparison"
    C_FN = "_strip_marker_for_comparison"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        msgs = fx.get("messages")
        if isinstance(msgs, list):
            msgs = [dict(m) if isinstance(m, dict) else m for m in msgs]
        r = self._fn(msgs)
        if isinstance(r, list):
            return ",".join(str(m.get("_db_persisted", "-")) if isinstance(m, dict) else "raw" for m in r)
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
