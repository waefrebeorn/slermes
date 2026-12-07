"""twin for agent/agent_runtime_helpers.py:convert_to_trajectory_format."""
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
    PY_FN = "convert_to_trajectory_format"
    C_FN = "convert_to_trajectory_format"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(_format_tools_for_system_message=lambda: "TOOLS")
        msgs = fx.get("messages") or [{"role": "system", "content": "s"}, {"role": "user", "content": "hi"}]
        r = self._fn(agent, msgs, fx.get("user_query") or "hi", True)
        return "count:%d|%s" % (len(r), "TOOLS" in str(r[0].get("value") if r else ""))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
