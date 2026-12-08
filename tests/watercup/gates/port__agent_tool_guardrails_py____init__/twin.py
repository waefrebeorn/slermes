"""twin for agent/tool_guardrails.py:ToolCallGuardrailController.__init__."""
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
    PY_FN = "ToolCallGuardrailController.__init__"
    C_FN = "ToolCallGuardrailController.__init__"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("ToolCallGuardrailController")
        if owner_cls is None:
            return "noclass"
        try:
            obj = owner_cls()
            return "hasconfig:%s" % (obj.config is not None)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
