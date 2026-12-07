"""twin for agent/conversation_loop.py:_restore_user_after_reference_handoff."""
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
    PY_FN = "_restore_user_after_reference_handoff"
    C_FN = "_restore_user_after_reference_handoff"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        msgs = list(fx.get("messages") or [])
        r = self._fn(msgs, fx.get("user_message") or "ask")
        return "%s|%d" % (r, len(msgs))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
