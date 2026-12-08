"""twin for agent/tool_executor.py:_record_persisted_path_for_stub."""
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
    PY_FN = "_record_persisted_path_for_stub"
    C_FN = "_record_persisted_path_for_stub"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(_tool_guardrails=types.SimpleNamespace(record_persisted_result=lambda *a: None))
        try:
            r = self._fn(agent, fx.get("tool_call_id") or "id1", fx.get("result") or "no path here")
            return "returned" if r is None else "value"
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
