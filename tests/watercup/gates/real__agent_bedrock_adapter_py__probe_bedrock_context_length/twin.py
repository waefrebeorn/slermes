"""twin for agent/bedrock_adapter.py:probe_bedrock_context_length."""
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
    PY_FN = "probe_bedrock_context_length"
    C_FN = "probe_bedrock_context_length"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_get_bedrock_runtime_client", None)
        def _boom(region, model=None):
            raise RuntimeError("no client")
        try:
            if saved is not None:
                mod._get_bedrock_runtime_client = _boom
            r = self._fn(fx.get("model_id") or "m1", fx.get("region") or "us-east-1")
            return "None" if r is None else str(r)
        finally:
            if saved is not None:
                mod._get_bedrock_runtime_client = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
