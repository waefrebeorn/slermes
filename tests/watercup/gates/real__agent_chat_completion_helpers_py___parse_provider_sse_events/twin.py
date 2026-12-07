"""twin for agent/chat_completion_helpers.py:_parse_provider_sse_events."""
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
    PY_FN = "_parse_provider_sse_events"
    C_FN = "_parse_provider_sse_events"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("text") or "data: hello\n\n")
        first = r[0] if r else {}
        data = first.get("data") if isinstance(first, dict) else None
        joined = ",".join(data) if isinstance(data, list) else str(data)
        return "%d|%s" % (len(r), joined)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
