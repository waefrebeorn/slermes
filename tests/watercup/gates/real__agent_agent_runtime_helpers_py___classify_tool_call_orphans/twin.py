"""twin for agent/agent_runtime_helpers.py:_classify_tool_call_orphans."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/agent_runtime_helpers.py"
    PY_FN = "_classify_tool_call_orphans"
    C_FN = "_classify_tool_call_orphans"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        msgs = fx.get("messages") or [{"role": "assistant", "tool_calls": [{"id": "c1"}]}, {"role": "tool", "tool_call_id": "c9", "content": "r"}]
        r = self._fn(msgs)
        return "%d|%d|%d|%d" % (len(r[0]), len(r[1]), len(r[2]), len(r[3]))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
