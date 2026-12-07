"""twin for agent/relay_llm.py:_provider_request."""
import asyncio
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/relay_llm.py"
    PY_FN = "_provider_request"
    C_FN = "_provider_request"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        req = types.SimpleNamespace(content=fx.get("content") or {"x": 1})
        r = self._fn(fx.get("original") or {"x": 1}, req, relay_request_body={"x": 1}, codec_baseline_body=None, metadata=None)
        return str(r.get("x")) if isinstance(r, dict) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
