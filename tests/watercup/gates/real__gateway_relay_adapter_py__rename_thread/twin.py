"""twin for gateway/relay/adapter.py:rename_thread."""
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
    PY_FN = "rename_thread"
    C_FN = "rename_thread"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import asyncio as _asyncio
        R = object.__new__(_Sub)
        R._scope_by_chat = {}
        R._platform_by_chat = {}
        R._dm_user_by_chat = {}
        R._profile_by_chat = {}
        async def _fake_gated(chat_id, frame, decline_level=None, subject=None, **kw):
            return {"success": True} if fx.get("gated_ok") else None
        R._gated_op = _fake_gated
        r = _asyncio.run(R.rename_thread(fx.get("thread_id") or "", fx.get("name") or "", parent_chat_id=fx.get("parent_chat_id")))
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
