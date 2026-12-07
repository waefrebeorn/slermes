"""twin for agent/chat_completion_helpers.py:_consume_ephemeral_reasoning_off."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/chat_completion_helpers.py"
    PY_FN = "_consume_ephemeral_reasoning_off"
    C_FN = "_consume_ephemeral_reasoning_off"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(_ephemeral_reasoning_off=True)
        r = self._fn(agent)
        return "%s|%s" % (r, agent._ephemeral_reasoning_off)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
