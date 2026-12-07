"""twin for agent/conversation_loop.py:_clone_message_for_send."""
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
    PY_FN = "_clone_message_for_send"
    C_FN = "_clone_message_for_send"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        msg = fx.get("msg") or {"role": "user", "a": {"b": [1, 2]}}
        r = self._fn(msg)
        return "%s|%s" % (r["a"]["b"], r is not msg)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
