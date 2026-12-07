"""twin for agent/auxiliary_client.py:_resolve_fallback_entry."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_resolve_fallback_entry"
    C_FN = "*auxc_resolve_fallback_entry_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod.resolve_provider_client
        class _Fake:
            pass
        try:
            if fx.get("found"):
                mod.resolve_provider_client = lambda *a, **kw: (_Fake(), kw.get("model") or "m")
            else:
                mod.resolve_provider_client = lambda *a, **kw: (None, None)
            entry = {}
            if fx.get("has_provider"):
                entry["provider"] = "openai"
            if fx.get("has_model"):
                entry["model"] = "gpt-4o"
            client, model = self._fn(entry)
            return "client" if client is not None else "none"
        finally:
            mod.resolve_provider_client = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
