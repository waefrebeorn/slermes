"""twin for agent/background_review.py:_resolve_review_runtime."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/background_review.py"
    PY_FN = "_resolve_review_runtime"
    C_FN = "_resolve_review_runtime"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(provider="p", model="m", _credential_pool=None, request_overrides={})
        agent._current_main_runtime = lambda: {}
        try:
            r = self._fn(agent, fx.get("task_cfg") or {})
            return json.dumps(r, sort_keys=True, default=str)[:60]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
