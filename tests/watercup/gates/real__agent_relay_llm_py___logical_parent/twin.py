"""twin for agent/relay_llm.py:_logical_parent."""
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
    PY_FN = "_logical_parent"
    C_FN = "_logical_parent"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        rt = getattr(mod, "relay_runtime", None)
        saved_turn = getattr(rt, "active_turn", None) if rt is not None else None
        session = types.SimpleNamespace(session_id="s1")
        try:
            if rt is not None and saved_turn is not None:
                rt.active_turn = lambda *a, **kw: None
            r = self._fn(types.SimpleNamespace(), session, None, {"api_request_id": "r1"})
            return "None" if r is None else "value"
        finally:
            if rt is not None and saved_turn is not None:
                rt.active_turn = saved_turn

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
