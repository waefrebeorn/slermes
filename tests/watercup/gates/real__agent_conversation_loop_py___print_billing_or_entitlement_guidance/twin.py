"""twin for agent/conversation_loop.py:_print_billing_or_entitlement_guidance."""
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
    PY_FN = "_print_billing_or_entitlement_guidance"
    C_FN = "_print_billing_or_entitlement_guidance"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_pg = getattr(mod, "_print_guidance", None)
        saved_msg = getattr(mod, "_billing_or_entitlement_message", None)
        agent = types.SimpleNamespace()
        try:
            if saved_pg is not None:
                mod._print_guidance = lambda a, msg: True
            if saved_msg is not None:
                mod._billing_or_entitlement_message = lambda **kw: "guide-text"
            return str(self._fn(agent, capability="model access", provider="p1", base_url="https://x.example", model="m1"))
        finally:
            if saved_pg is not None:
                mod._print_guidance = saved_pg
            if saved_msg is not None:
                mod._billing_or_entitlement_message = saved_msg

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
