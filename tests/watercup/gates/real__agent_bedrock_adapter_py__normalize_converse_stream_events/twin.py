"""twin for agent/bedrock_adapter.py:normalize_converse_stream_events."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/bedrock_adapter.py"
    PY_FN = "normalize_converse_stream_events"
    C_FN = "normalize_converse_stream_events"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "stream_converse_with_callbacks", None)
        try:
            if saved is not None:
                mod.stream_converse_with_callbacks = lambda stream: "streamed"
            return str(self._fn([]))
        finally:
            if saved is not None:
                mod.stream_converse_with_callbacks = saved


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
