"""twin for agent/conversation_loop.py:_maybe_inject_run_budget_wrapup."""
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
    PY_FN = "_maybe_inject_run_budget_wrapup"
    C_FN = "_maybe_inject_run_budget_wrapup"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace()
        return str(self._fn(agent, fx.get("messages") or []))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
