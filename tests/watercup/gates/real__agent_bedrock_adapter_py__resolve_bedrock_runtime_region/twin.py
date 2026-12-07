"""twin for agent/bedrock_adapter.py:resolve_bedrock_runtime_region."""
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
    PY_FN = "resolve_bedrock_runtime_region"
    C_FN = "resolve_bedrock_runtime_region"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("config") or {"bedrock": {"region": "ap-south-1"}}))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
