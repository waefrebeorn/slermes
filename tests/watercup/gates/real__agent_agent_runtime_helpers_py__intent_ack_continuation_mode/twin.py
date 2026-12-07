"""twin for agent/agent_runtime_helpers.py:intent_ack_continuation_mode."""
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
    PY_FN = "intent_ack_continuation_mode"
    C_FN = "intent_ack_continuation_mode"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(_intent_ack_continuation=True, model="m1")
        return str(self._fn(agent))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
