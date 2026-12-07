"""twin for gateway/relay/adapter.py:send_native_task_card_progress."""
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
    PY_FN = "send_native_task_card_progress"
    C_FN = "send_native_task_card_progress"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import asyncio as _asyncio
        R = object.__new__(_Sub)
        R._task_card_metadata = lambda reply_to, metadata: dict(metadata or {})
        async def _fake_card(*a, **kw):
            return {"success": True, "message_id": "m3"}
        R._card_frame = _fake_card
        r = _asyncio.run(R.send_native_task_card_progress(fx.get("chat_id") or "c1", fx.get("tasks") or [], title="Hermes is working"))
        return "%s|%s|card" % (r.success, r.message_id or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
