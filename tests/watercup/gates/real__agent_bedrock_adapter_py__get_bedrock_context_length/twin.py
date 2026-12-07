"""twin for agent/bedrock_adapter.py:get_bedrock_context_length."""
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
    PY_FN = "get_bedrock_context_length"
    C_FN = "get_bedrock_context_length"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "bedrock_static_context_length", None)
        try:
            if saved is not None:
                mod.bedrock_static_context_length = lambda model_id: 200000
            r = self._fn(fx.get("model_id") or "m1", probe=False)
            return str(r)
        finally:
            if saved is not None:
                mod.bedrock_static_context_length = saved


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
