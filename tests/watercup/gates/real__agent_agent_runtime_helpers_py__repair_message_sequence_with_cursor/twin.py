"""twin for agent/agent_runtime_helpers.py:repair_message_sequence_with_cursor."""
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
    PY_FN = "repair_message_sequence_with_cursor"
    C_FN = "repair_message_sequence_with_cursor"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(_last_flushed_db_idx=0)
        msgs = [dict(m) for m in (fx.get("messages") or [{"role": "user", "content": "hi"}, {"role": "assistant", "content": "yo"}])]
        r = self._fn(agent, msgs)
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
