"""twin for agent/bedrock_adapter.py:bedrock_model_ids_or_none."""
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
    PY_FN = "bedrock_model_ids_or_none"
    C_FN = "bedrock_model_ids_or_none"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_disc = getattr(mod, "discover_bedrock_models", None)
        saved_region = getattr(mod, "resolve_bedrock_runtime_region", None)
        try:
            if saved_disc is not None:
                mod.discover_bedrock_models = lambda region: []
            if saved_region is not None:
                mod.resolve_bedrock_runtime_region = lambda: "us-east-1"
            r = self._fn()
            return "None" if r is None else "count:%d" % len(r)
        finally:
            if saved_disc is not None:
                mod.discover_bedrock_models = saved_disc
            if saved_region is not None:
                mod.resolve_bedrock_runtime_region = saved_region

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
