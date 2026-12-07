"""twin for agent/bedrock_adapter.py:bedrock_openai_region_from_base_url."""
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
    PY_FN = "bedrock_openai_region_from_base_url"
    C_FN = "bedrock_openai_region_from_base_url"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("base_url") or "https://bedrock-mantle.us-east-1.api.aws/openai/v1")
        return str(r) if r else "None"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
