"""twin for agent/auxiliary_client.py:_complete_relay_auxiliary_call."""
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
    PY_FN = "_complete_relay_auxiliary_call"
    C_FN = "*auxc_relay_complete_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import agent.relay_llm as _relay
        saved = _relay.complete_logical_call
        captured = {}
        def _cap(request_id, **kw):
            captured.update(kw)
            captured["request_id"] = request_id
        attempt = None
        if fx.get("has_attempt"):
            import types as _types
            err = RuntimeError("boom")
            if fx.get("embedded"):
                import agent.auxiliary_call_outcome as _aco
                setattr(err, _aco.PROVIDER_ERROR_ATTR, {"code": "x"})
            failure = _types.SimpleNamespace(verdict=_types.SimpleNamespace(reason=_types.SimpleNamespace(value=fx.get("verdict") or "")))
            attempt = _types.SimpleNamespace(error=err, failure=failure, provider="p1", model="m1")
        ctx = {"request_id": "r1", "task": "vision", "attempt": attempt}
        token = mod._RELAY_AUX_CALL_CONTEXT.set(ctx)
        try:
            _relay.complete_logical_call = _cap
            try:
                self._fn(outcome=fx.get("outcome") or "success", error_class=fx.get("error_class"))
            except Exception:
                return "raise"
            ec = captured.get("error_class")
            if ec is None:
                ec = fx.get("classifier") or "none"
            return "%s|%s" % (captured.get("outcome") or "success", ec)
        finally:
            _relay.complete_logical_call = saved
            mod._RELAY_AUX_CALL_CONTEXT.reset(token)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
