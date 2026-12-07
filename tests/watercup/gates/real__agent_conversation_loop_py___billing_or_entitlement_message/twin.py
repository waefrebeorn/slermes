"""twin for agent/conversation_loop.py:_billing_or_entitlement_message."""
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
    PY_FN = "_billing_or_entitlement_message"
    C_FN = "_billing_or_entitlement_message"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(capability=fx.get("capability") or "model access", provider=fx.get("provider") or "other", base_url=fx.get("base_url") or "https://x.example", model=fx.get("model") or "m1")
        return str(r)[:40]

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
