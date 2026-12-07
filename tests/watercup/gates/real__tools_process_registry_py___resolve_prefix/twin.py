"""twin for tools/process_registry.py:_resolve_prefix."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/process_registry.py"
    PY_FN = "_resolve_prefix"
    C_FN = "_resolve_prefix"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod)["ProcessRegistry"]
        obj = object.__new__(cls)
        import threading as _th
        obj._lock = _th.RLock()
        session = types.SimpleNamespace(id="abc123def")
        obj._running = {"abc123def": session}
        obj._finished = {}
        try:
            r = obj._resolve_prefix(fx.get("prefix") or "abc")
            return str(r.id) if r is not None and hasattr(r, "id") else str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
