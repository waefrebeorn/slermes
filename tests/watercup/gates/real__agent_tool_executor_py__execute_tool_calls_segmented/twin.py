"""twin for agent/tool_executor.py:execute_tool_calls_segmented."""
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
    PY_FN = "execute_tool_calls_segmented"
    C_FN = "execute_tool_calls_segmented"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(_interrupt_requested=False)
        msg = types.SimpleNamespace(tool_calls=[])
        try:
            r = self._fn(agent, msg, [], "t1", segments=fx.get("segments") or [])
            return "returned" if r is None else "value"
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
