"""twin for gateway/relay/adapter.py:_notify_prompt_expired."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/relay/adapter.py"
    PY_FN = "_notify_prompt_expired"
    C_FN = "_notify_prompt_expired"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import asyncio as _asyncio
        R = object.__new__(_Sub)
        calls = []
        R._send_lifecycle_ack = lambda chat_id, text, meta=None: calls.append(chat_id)
        saved_t = mod.t
        stub_event = types.SimpleNamespace(source=types.SimpleNamespace(chat_id=fx.get("chat_id"), thread_id=None))
        try:
            mod.t = lambda key: "expired-text"
            _asyncio.run(R._notify_prompt_expired(stub_event))
            return "ack:%s|expired-text" % calls[0] if calls else "none"
        finally:
            mod.t = saved_t

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
