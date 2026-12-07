"""twin for agent/conversation_compression.py:_insert_real_user_anchor."""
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
    PY_FN = "_insert_real_user_anchor"
    C_FN = "_insert_real_user_anchor"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        msgs = [dict(m) for m in (fx.get("messages") or [])]
        anchor = dict(fx.get("anchor") or {"role": "user", "content": "anchor text"})
        r = self._fn(msgs, anchor)
        return "%s|%d" % (r, len(msgs))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
