"""twin for agent/auxiliary_client.py:_fail_relay_auxiliary_call."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_fail_relay_auxiliary_call"
    C_FN = "*auxc_relay_fail_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import agent.relay_llm as _relay
        import agent.auxiliary_call_outcome as _aco
        saved_complete = _relay.complete_logical_call
        saved_is = _aco.is_cancellation
        captured = {}
        def _cap(request_id, **kw):
            captured.update(kw)
        ctx = {"request_id": "r1", "task": "vision", "attempt": None, "provider": "p1", "model": "m1", "api_mode": "chat_completions", "attempt_count": 1}
        token = mod._RELAY_AUX_CALL_CONTEXT.set(ctx)
        try:
            _relay.complete_logical_call = _cap
            _aco.is_cancellation = lambda exc: bool(fx.get("cancel"))
            self._fn(RuntimeError("boom"))
            oc = captured.get("outcome") or "none"
            if oc == "cancelled":
                return "cancelled|%s" % (captured.get("error_class") or "none")
            return oc
        finally:
            _relay.complete_logical_call = saved_complete
            _aco.is_cancellation = saved_is
            mod._RELAY_AUX_CALL_CONTEXT.reset(token)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
