"""twin for gateway/relay/adapter.py:send_typing."""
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
    PY_FN = "send_typing"
    C_FN = "send_typing"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import asyncio as _asyncio
        R = object.__new__(_Sub)
        R._status_text = dict(fx.get("status_text") or {})
        R._transport = types.SimpleNamespace() if fx.get("has_transport") else None
        calls = []
        async def _fake_frame(chat_id, metadata, phrase, op_name):
            calls.append("%s|%s" % (chat_id, phrase if phrase else "none"))
        R._typing_frame = _fake_frame
        _asyncio.run(R.send_typing(fx.get("chat_id") or "c1"))
        return "frame:%s" % calls[0] if calls else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
