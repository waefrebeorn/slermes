"""twin for agent/conversation_loop.py:_ollama_context_limit_error."""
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
    PY_FN = "_ollama_context_limit_error"
    C_FN = "_ollama_context_limit_error"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(tools=[], _ollama_num_ctx=1024, model="m1")
        r = self._fn(agent, int(fx.get("request_tokens") or 1000))
        return "None" if r is None else str(r)[:40]

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
