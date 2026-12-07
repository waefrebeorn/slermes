"""twin for agent/bedrock_adapter.py:_convert_content_to_converse."""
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
    PY_FN = "_convert_content_to_converse"
    C_FN = "_convert_content_to_converse"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("content") or "hello")
        return str(r[0].get("text")) if isinstance(r, list) and r else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
