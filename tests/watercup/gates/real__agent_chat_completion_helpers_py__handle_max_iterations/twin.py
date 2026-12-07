"""twin for agent/chat_completion_helpers.py:handle_max_iterations."""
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
    PY_FN = "handle_max_iterations"
    C_FN = "handle_max_iterations"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(max_iterations=5, suppress_status_output=True, _consecutive_stale_streams=0)
        agent._safe_print = lambda *a, **kw: None
        try:
            r = self._fn(agent, [{"role": "user", "content": "hi"}], 5)
            return "ok" if str(r).startswith("I ran out of steps") else "other:%s" % str(r)[:20]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
