"""twin for agent/tool_guardrails.py:toolguard_synthetic_result."""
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
    PY_MODULE = "agent/tool_guardrails.py"
    PY_FN = "toolguard_synthetic_result"
    C_FN = "toolguard_synthetic_result"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("ToolGuardrailDecision")
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        object.__setattr__(obj, "action", "allow")
        object.__setattr__(obj, "code", "allow")
        object.__setattr__(obj, "message", "")
        object.__setattr__(obj, "tool_name", "")
        object.__setattr__(obj, "count", 0)
        object.__setattr__(obj, "signature", None)
        try:
            r = self._fn(obj)
            return str(r)[:60]
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
