"""twin for agent/bedrock_adapter.py:resolve_bedrock_bearer_token."""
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
    PY_FN = "resolve_bedrock_bearer_token"
    C_FN = "resolve_bedrock_bearer_token"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("env") or {"AWS_BEARER_TOKEN_BEDROCK": " tok "}))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
