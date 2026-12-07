"""twin for gateway/relay/adapter.py:prime_routing_cache."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/relay/adapter.py"
    PY_FN = "prime_routing_cache"
    C_FN = "prime_routing_cache"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        R = object.__new__(_Sub)
        calls = []
        R._capture_scope = lambda event, fill_only=False: calls.append(fill_only)
        src = types.SimpleNamespace(chat_id="c1") if fx.get("has_source") else None
        event = types.SimpleNamespace(source=src) if fx.get("has_source") else None
        R.prime_routing_cache(event)
        return "captured" if calls and calls[0] is True else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
