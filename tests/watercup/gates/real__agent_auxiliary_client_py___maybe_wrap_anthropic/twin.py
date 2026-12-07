"""twin for agent/auxiliary_client.py:_maybe_wrap_anthropic."""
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
    PY_FN = "_maybe_wrap_anthropic"
    C_FN = "auxc_maybe_wrap_anthropic_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        Stub = mod._AuxProbeClientStub
        class _CallbackClient:
            pass
        if fx.get("is_stub"):
            client = Stub()
        elif fx.get("is_special"):
            client = mod.AnthropicAuxiliaryClient.__new__(mod.AnthropicAuxiliaryClient)
        elif fx.get("declares"):
            client = types.SimpleNamespace(HERMES_SKIP_TRANSPORT_WRAP=True)
        else:
            client = types.SimpleNamespace()
        saved_speaks = mod._endpoint_speaks_anthropic_messages
        try:
            mod._endpoint_speaks_anthropic_messages = lambda url: bool(fx.get("speaks"))
            r = self._fn(client, fx.get("model") or "m1", "k", fx.get("base") or "https://x.example", fx.get("api_mode"))
            return "same" if r is client else "wrap"
        finally:
            mod._endpoint_speaks_anthropic_messages = saved_speaks

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
