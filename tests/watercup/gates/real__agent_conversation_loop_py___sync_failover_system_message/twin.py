"""twin for agent/conversation_loop.py:_sync_failover_system_message."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_loop.py"
    PY_FN = "_sync_failover_system_message"
    C_FN = "_sync_failover_system_message"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(_cached_system_prompt="", ephemeral_system_prompt=None)
        return str(self._fn(agent, fx.get("api_messages") or [], fx.get("active_system_prompt") or "active"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
