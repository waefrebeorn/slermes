"""twin for agent/bedrock_adapter.py:_get_bedrock_control_client."""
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
    PY_FN = "_get_bedrock_control_client"
    C_FN = "_get_bedrock_control_client"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_cached_client", None)
        try:
            if saved is not None:
                mod._cached_client = lambda cache, service, region, **kw: "client"
            r = self._fn(fx.get("region") or "us-east-1")
            return str(r)
        finally:
            if saved is not None:
                mod._cached_client = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
