"""twin for agent/bedrock_adapter.py:build_bedrock_openai_http_client."""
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
    PY_FN = "build_bedrock_openai_http_client"
    C_FN = "build_bedrock_openai_http_client"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = types.ModuleType("httpx")
        class _Client:
            def __init__(self, **kw):
                self.kw = kw
        stub.Client = _Client
        saved = getattr(mod, "httpx", None)
        try:
            if saved is not None:
                mod.httpx = stub
            r = self._fn(fx.get("region") or "us-east-1")
            return type(r).__name__
        finally:
            if saved is not None:
                mod.httpx = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
