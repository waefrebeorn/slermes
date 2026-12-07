"""twin for agent/bedrock_adapter.py:build_converse_kwargs."""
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
    PY_FN = "build_converse_kwargs"
    C_FN = "build_converse_kwargs"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        msgs = fx.get("messages") or [{"role": "user", "content": "hello"}]
        r = self._fn(fx.get("model") or "anthropic.claude-3-5-sonnet", msgs)
        return "keys:%d" % len(r) if isinstance(r, dict) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
