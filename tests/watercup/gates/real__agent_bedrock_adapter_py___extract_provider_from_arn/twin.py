"""twin for agent/bedrock_adapter.py:_extract_provider_from_arn."""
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
    PY_FN = "_extract_provider_from_arn"
    C_FN = "_extract_provider_from_arn"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("arn") or "arn:aws:bedrock:us-east-1::foundation-model/anthropic.claude-v2"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
