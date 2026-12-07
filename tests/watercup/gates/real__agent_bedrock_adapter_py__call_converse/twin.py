"""twin for agent/bedrock_adapter.py:call_converse."""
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
    PY_FN = "call_converse"
    C_FN = "call_converse"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_get_bedrock_runtime_client", None)
        def _boom(region, model=None):
            raise RuntimeError("no client")
        try:
            if saved is not None:
                mod._get_bedrock_runtime_client = _boom
            try:
                r = self._fn("us-east-1", "anthropic.claude-3-5-sonnet", [{"role": "user", "content": "hi"}])
                return "value:%s" % type(r).__name__
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            if saved is not None:
                mod._get_bedrock_runtime_client = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
