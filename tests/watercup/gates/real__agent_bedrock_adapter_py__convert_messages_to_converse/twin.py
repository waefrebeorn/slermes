"""twin for agent/bedrock_adapter.py:convert_messages_to_converse."""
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
    PY_FN = "convert_messages_to_converse"
    C_FN = "convert_messages_to_converse"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("messages") or [])
        return "count:%d" % len(r[1]) if isinstance(r, tuple) and isinstance(r[1], list) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
