"""twin for gateway/pairing.py:_sync_live_adapter_allowlist_remove."""
import contextlib
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/pairing.py"
    PY_FN = "_sync_live_adapter_allowlist_remove"
    C_FN = "_sync_live_adapter_allowlist_remove"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_iter_live_gateway_adapters", None)
        try:
            if saved is not None:
                mod._iter_live_gateway_adapters = lambda: iter([])
            r = self._fn(fx.get("platform") or "telegram", fx.get("user_id") or "u1")
            return "returned" if r is None else "value"
        finally:
            if saved is not None:
                mod._iter_live_gateway_adapters = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
