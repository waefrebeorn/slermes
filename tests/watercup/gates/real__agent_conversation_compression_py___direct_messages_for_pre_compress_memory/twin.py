"""twin for agent/conversation_compression.py:_direct_messages_for_pre_compress_memory."""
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
    PY_FN = "_direct_messages_for_pre_compress_memory"
    C_FN = "_direct_messages_for_pre_compress_memory"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        msgs = [dict(m) for m in (fx.get("messages") or [])]
        r = self._fn(msgs)
        return ",".join(str(m.get("role")) for m in r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
