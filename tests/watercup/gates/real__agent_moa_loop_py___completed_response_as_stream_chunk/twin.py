"""twin for agent/moa_loop.py:_completed_response_as_stream_chunk."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/moa_loop.py"
    PY_FN = "_completed_response_as_stream_chunk"
    C_FN = "_completed_response_as_stream_chunk"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        response = types.SimpleNamespace(choices=[])
        try:
            r = self._fn(response)
            return "value:%s" % type(r).__name__
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
