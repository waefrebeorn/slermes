"""twin for agent/agent_runtime_helpers.py:repair_empty_non_final_messages."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

_PLACEHOLDER = "[interrupt: no assistant output for this turn]"


class _Twin(TwinBase):
    PY_MODULE = "agent/agent_runtime_helpers.py"
    PY_FN = "repair_empty_non_final_messages"
    C_FN = "repair_empty_non_final_messages"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        messages = fx.get("messages") or []
        r = self._fn(messages)
        if not isinstance(r, list):
            return "none"
        healed = 0
        parts = []
        for m in r:
            if isinstance(m, dict):
                role = m.get("role") or "-"
                wh = 1 if m.get("content") == _PLACEHOLDER else 0
            else:
                role = "-"
                wh = 0
            healed += wh
            parts.append("%s:%d" % (role, wh))
        return "n=%d|h=%d|%s" % (len(r), healed, ",".join(parts))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
