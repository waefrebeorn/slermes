"""twin for agent/bedrock_adapter.py:discover_bedrock_models."""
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
    PY_FN = "discover_bedrock_models"
    C_FN = "discover_bedrock_models"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_client = getattr(mod, "_get_bedrock_control_client", None)
        def _boom(region):
            raise RuntimeError("no client")
        try:
            if saved_client is not None:
                mod._get_bedrock_control_client = _boom
            r = self._fn(fx.get("region") or "us-east-1")
            return "count:%d" % len(r) if isinstance(r, list) else str(r)
        finally:
            if saved_client is not None:
                mod._get_bedrock_control_client = saved_client

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
