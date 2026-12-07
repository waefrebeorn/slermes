"""twin for agent/conversation_loop.py:_rewrite_system_content_blocks."""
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
    PY_FN = "_rewrite_system_content_blocks"
    C_FN = "_rewrite_system_content_blocks"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        msg = dict(fx.get("system_message") or {"role": "system", "content": "plain"})
        return str(self._fn(msg, fx.get("effective") or "eff"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
