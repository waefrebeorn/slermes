"""twin for agent/conversation_compression.py:conversation_history_after_compression."""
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
    PY_FN = "conversation_history_after_compression"
    C_FN = "conversation_history_after_compression"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(_last_compression_attempt_recorded=bool(fx.get("recorded")), _last_compression_attempt_in_place=fx.get("in_place"))
        msgs = [dict(m) for m in (fx.get("messages") or [])]
        r = self._fn(agent, msgs, [])
        return "None" if r is None else str(len(r))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
