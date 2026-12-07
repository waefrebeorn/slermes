"""twin for agent/chat_completion_helpers.py:_provider_stream_error_from_json_decode_error."""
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
    PY_FN = "_provider_stream_error_from_json_decode_error"
    C_FN = "_provider_stream_error_from_json_decode_error"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        err = json.JSONDecodeError("bad", fx.get("doc") or "doc-text", 0)
        r = self._fn(err)
        return type(r).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
