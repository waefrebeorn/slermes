"""twin for agent/context_compressor.py:_retire_stale_tool_result_images."""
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
    PY_FN = "_retire_stale_tool_result_images"
    C_FN = "_retire_stale_tool_result_images"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        obj = object.__new__(mod.ContextCompressor)
        msgs = [dict(m) for m in (fx.get("messages") or [])]
        r = self._fn(msgs, int(fx.get("keep_newest") or 1))
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
