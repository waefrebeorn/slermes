"""twin for agent/chat_completion_helpers.py:_build_partial_stream_stub."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/chat_completion_helpers.py"
    PY_FN = "_build_partial_stream_stub"
    C_FN = "_build_partial_stream_stub"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn("assistant", fx.get("full_content") or "partial-text", None, "m1", None)
        return "%s|%s" % (getattr(r, "id", None), getattr(r, "finish_reason", None) or (r.get("finish_reason") if isinstance(r, dict) else None))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
