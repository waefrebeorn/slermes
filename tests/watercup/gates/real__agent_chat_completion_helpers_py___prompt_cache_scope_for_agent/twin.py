"""twin for agent/chat_completion_helpers.py:_prompt_cache_scope_for_agent."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/chat_completion_helpers.py"
    PY_FN = "_prompt_cache_scope_for_agent"
    C_FN = "_prompt_cache_scope_for_agent"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(session_id=fx.get("session_id") or "s1")
        r = self._fn(agent)
        return "none" if r is None else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
