"""twin for gateway/relay/adapter.py:on_interrupt."""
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
    PY_FN = "on_interrupt"
    C_FN = "on_interrupt"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import asyncio as _asyncio
        R = object.__new__(_Sub)
        calls = []
        async def _fake_interrupt(session_key, chat_id):
            calls.append("%s:%s" % (session_key, chat_id))
        R.interrupt_session_activity = _fake_interrupt
        _asyncio.run(R.on_interrupt(fx.get("session_key") or "s1", fx.get("chat_id") or "c1"))
        return "interrupt:%s" % calls[0] if calls else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
