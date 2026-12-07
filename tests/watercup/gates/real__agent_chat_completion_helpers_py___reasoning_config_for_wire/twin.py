"""twin for agent/chat_completion_helpers.py:_reasoning_config_for_wire."""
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
    PY_FN = "_reasoning_config_for_wire"
    C_FN = "_reasoning_config_for_wire"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(reasoning_config=fx.get("reasoning_config") or {"enabled": True}, _ephemeral_reasoning_off=False, _reasoning_effort_rejected=False, _reasoning_disable_rejected=False)
        r = self._fn(agent)
        if isinstance(r, dict):
            return "enabled:%s" % r.get("enabled")
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
