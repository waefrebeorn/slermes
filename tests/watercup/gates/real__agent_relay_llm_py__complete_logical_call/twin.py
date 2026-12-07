"""twin for agent/relay_llm.py:complete_logical_call."""
import asyncio
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/relay_llm.py"
    PY_FN = "complete_logical_call"
    C_FN = "complete_logical_call"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        rt = getattr(mod, "relay_runtime", None)
        saved_turn = getattr(rt, "active_turn", None) if rt is not None else None
        try:
            if rt is not None and saved_turn is not None:
                rt.active_turn = lambda *a, **kw: None
            r = self._fn(fx.get("api_request_id") or "r1", outcome="ok")
            return "returned" if r is None else "value"
        finally:
            if rt is not None and saved_turn is not None:
                rt.active_turn = saved_turn

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
