"""twin for agent/conversation_loop.py:_billing_failure_result."""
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
    PY_FN = "_billing_failure_result"
    C_FN = "_billing_failure_result"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_msg = getattr(mod, "_billing_or_entitlement_message", None)
        try:
            if saved_msg is not None:
                mod._billing_or_entitlement_message = lambda **kw: "guide-text"
            classified = types.SimpleNamespace(billing_unverified=False, reason=types.SimpleNamespace(value="billing"), retryable=False)
            r = self._fn(classified=classified, summary=fx.get("summary") or "sum", messages=[], api_call_count=1, provider="p1", base_url="https://x.example", model="m1")
            return "failed:%s|keys:%d" % (r.get("failed"), len(r)) if isinstance(r, dict) else str(r)
        finally:
            if saved_msg is not None:
                mod._billing_or_entitlement_message = saved_msg

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
