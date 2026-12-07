"""twin for agent/conversation_loop.py:_compression_deferred_result."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_loop.py"
    PY_FN = "_compression_deferred_result"
    C_FN = "_compression_deferred_result"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(session_id="s1")
        r = self._fn(agent, fx.get("messages") or [], 1)
        return "keys:%s" % ",".join(sorted(r.keys())) if isinstance(r, dict) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
