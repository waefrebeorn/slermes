"""twin for agent/agent_runtime_helpers.py:sanitize_api_messages."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/agent_runtime_helpers.py"
    PY_FN = "sanitize_api_messages"
    C_FN = "sanitize_api_messages"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        msgs = [dict(m) for m in (fx.get("messages") or [{"role": "user", "content": "hi"}, {"role": "assistant", "content": "yo"}])]
        r = self._fn(msgs)
        return "count:%d" % len(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
