"""twin for agent/tool_executor.py:execute_tool_calls_concurrent."""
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
    PY_MODULE = "agent/tool_executor.py"
    PY_FN = "execute_tool_calls_concurrent"
    C_FN = "execute_tool_calls_concurrent"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(_interrupt_requested=True, log_prefix="")
        msg = types.SimpleNamespace(tool_calls=[])
        mod = self._mod
        saved = getattr(mod, "_budget_for_agent", None)
        try:
            if saved is not None:
                mod._budget_for_agent = lambda a: None
            try:
                r = self._fn(agent, msg, [], "t1")
                return "returned" if r is None else "value"
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            if saved is not None:
                mod._budget_for_agent = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
