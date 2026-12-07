"""twin for agent/conversation_compression.py:_mark_compression_blocked_transient."""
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
    PY_FN = "_mark_compression_blocked_transient"
    C_FN = "_mark_compression_blocked_transient"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(session_id="s1")
        comp = types.SimpleNamespace(_last_summary_error="err")
        self._fn(agent, comp, fx.get("reason") or "")
        return str(getattr(agent, "_compression_blocked_transient", "unset"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
