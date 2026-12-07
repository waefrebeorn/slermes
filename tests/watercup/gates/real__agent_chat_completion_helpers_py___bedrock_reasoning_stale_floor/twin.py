"""twin for agent/chat_completion_helpers.py:_bedrock_reasoning_stale_floor."""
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
    PY_FN = "_bedrock_reasoning_stale_floor"
    C_FN = "_bedrock_reasoning_stale_floor"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("model_id") or "us.anthropic.claude-opus-4-6-v1:0"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
