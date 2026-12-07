"""twin for agent/chat_completion_helpers.py:_merge_nous_portal_messages_extra_body."""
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
    PY_FN = "_merge_nous_portal_messages_extra_body"
    C_FN = "_merge_nous_portal_messages_extra_body"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(provider=fx.get("provider") or "other")
        kwargs = {"model": "m1"}
        r = self._fn(agent, kwargs, [])
        return "same" if r is kwargs else "other"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
