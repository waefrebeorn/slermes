"""twin for agent/bedrock_adapter.py:configure_bedrock_openai_client_kwargs."""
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
    PY_FN = "configure_bedrock_openai_client_kwargs"
    C_FN = "configure_bedrock_openai_client_kwargs"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("client_kwargs") or {})
        return "count:%d" % len(r) if isinstance(r, dict) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
