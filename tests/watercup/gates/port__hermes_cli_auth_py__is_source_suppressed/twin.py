"""twin for hermes_cli/auth.py:is_source_suppressed."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth.py"
    PY_FN = "is_source_suppressed"
    C_FN = "is_source_suppressed"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_load = getattr(mod, "_load_auth_store", None)
        store = {"suppressed_sources": {(fx.get("provider_id") or "openai"): [fx.get("source") or "env:X"]}}
        try:
            if saved_load is not None:
                mod._load_auth_store = lambda: store
            return str(self._fn(fx.get("provider_id") or "openai", fx.get("source") or "env:X"))
        finally:
            if saved_load is not None:
                mod._load_auth_store = saved_load

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
