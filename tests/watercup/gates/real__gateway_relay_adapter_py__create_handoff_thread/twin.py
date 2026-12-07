"""twin for gateway/relay/adapter.py:create_handoff_thread."""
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
    PY_FN = "create_handoff_thread"
    C_FN = "create_handoff_thread"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import asyncio as _asyncio
        R = object.__new__(_Sub)
        R._scope_by_chat = {}
        R._dm_user_by_chat = {}
        R._profile_by_chat = {}
        async def _fake_gated(chat_id, frame, decline_level=None, subject=None):
            return {"thread_id": fx.get("thread_id")} if fx.get("thread_id") else None
        R._gated_op = _fake_gated
        r = _asyncio.run(R.create_handoff_thread(fx.get("parent_chat_id") or "c1", fx.get("name") or "handoff"))
        return r if r else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
