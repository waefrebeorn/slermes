"""twin for agent/context_compressor.py:evict_stale_outbound_tool_images."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "evict_stale_outbound_tool_images"
    C_FN = "evict_stale_outbound_tool_images"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        msgs = [dict(m) for m in (fx.get("messages") or [])]
        r = self._fn(msgs)
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
