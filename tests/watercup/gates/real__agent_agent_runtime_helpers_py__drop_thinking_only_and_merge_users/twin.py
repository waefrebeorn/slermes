"""twin for agent/agent_runtime_helpers.py:drop_thinking_only_and_merge_users."""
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
    PY_FN = "drop_thinking_only_and_merge_users"
    C_FN = "drop_thinking_only_and_merge_users"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        msgs = fx.get("messages") or [{"role": "user", "content": "a"}, {"role": "assistant", "content": "", "reasoning_content": "thinking"}, {"role": "user", "content": "b"}]
        r = self._fn(msgs)
        return ",".join(str(m.get("role")) for m in r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
