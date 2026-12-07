"""twin for agent/conversation_loop.py:_maybe_grow_local_window."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_loop.py"
    PY_FN = "_maybe_grow_local_window"
    C_FN = "_maybe_grow_local_window"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(provider=fx.get("provider") or "openai", base_url=fx.get("base_url") or "")
        compressor = types.SimpleNamespace(context_length=8192)
        r = self._fn(agent, compressor, int(fx.get("request_tokens") or 1000))
        return "None" if r is None else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
