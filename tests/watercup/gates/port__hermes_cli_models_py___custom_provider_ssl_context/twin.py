"""twin for hermes_cli/models.py:_custom_provider_ssl_context."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "_custom_provider_ssl_context"
    C_FN = "_custom_provider_ssl_context"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("agent.model_metadata_http")
        stub.resolve_verify = lambda url: True
        saved_mmh = sys.modules.get("agent.model_metadata_http")
        try:
            sys.modules["agent.model_metadata_http"] = stub
            r = self._fn(fx.get("base_url") or "https://api.example")
            return "None" if r is None else type(r).__name__
        finally:
            if saved_mmh is None:
                sys.modules.pop("agent.model_metadata_http", None)
            else:
                sys.modules["agent.model_metadata_http"] = saved_mmh

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
