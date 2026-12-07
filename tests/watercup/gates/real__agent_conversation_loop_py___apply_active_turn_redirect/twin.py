"""twin for agent/conversation_loop.py:_apply_active_turn_redirect."""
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
    PY_FN = "_apply_active_turn_redirect"
    C_FN = "_apply_active_turn_redirect"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(_current_streamed_assistant_text="", _strip_think_blocks=lambda s: s)
        msgs = list(fx.get("messages") or [])
        r = self._fn(agent, msgs, fx.get("text") or "correction")
        return "len:%d" % len(msgs)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
