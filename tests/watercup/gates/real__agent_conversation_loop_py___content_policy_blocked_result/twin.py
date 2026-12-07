"""twin for agent/conversation_loop.py:_content_policy_blocked_result."""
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
    PY_FN = "_content_policy_blocked_result"
    C_FN = "_content_policy_blocked_result"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("messages") or [], int(fx.get("api_call_count") or 1), final_response=fx.get("final_response") or "blocked!", error_detail=fx.get("error_detail") or "bad")
        return "%s|%s" % (r.get("completed"), r.get("failure_reason")) if isinstance(r, dict) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
