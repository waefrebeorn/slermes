"""twin for agent/conversation_compression.py:_merge_anchor_into_user_message."""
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
    PY_FN = "_merge_anchor_into_user_message"
    C_FN = "_merge_anchor_into_user_message"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        target = dict(fx.get("target") or {})
        anchor = dict(fx.get("anchor") or {})
        self._fn(target, anchor)
        return str(target.get("content"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
