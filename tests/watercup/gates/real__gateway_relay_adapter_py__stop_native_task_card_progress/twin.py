"""twin for gateway/relay/adapter.py:stop_native_task_card_progress."""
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
    PY_FN = "stop_native_task_card_progress"
    C_FN = "stop_native_task_card_progress"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import asyncio as _asyncio
        R = object.__new__(_Sub)
        calls = []
        async def _fake_card(*a, **kw):
            calls.append(a)
            return {"success": True, "message_id": "m3"}
        R._card_frame = _fake_card
        R._task_card_metadata = lambda reply_to, metadata: dict(metadata or {})
        _asyncio.run(R.stop_native_task_card_progress(fx.get("chat_id") or "c1"))
        return "called" if calls else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
