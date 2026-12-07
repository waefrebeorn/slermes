"""twin for agent/conversation_loop.py:_redecorate_prompt_cache_for_provider."""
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
    PY_FN = "_redecorate_prompt_cache_for_provider"
    C_FN = "_redecorate_prompt_cache_for_provider"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace()
        try:
            r = self._fn(agent, fx.get("api_messages") or [])
            return "lens:%d|%s|%d" % (len(r[0]), r[1], len(r[2])) if isinstance(r, tuple) else str(r)[:40]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
