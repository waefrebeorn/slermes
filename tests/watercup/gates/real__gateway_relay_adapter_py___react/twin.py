"""twin for gateway/relay/adapter.py:_react."""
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
    PY_FN = "_react"
    C_FN = "_react"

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
        async def _fake_gated(chat_id, frame, decline_level=None):
            return {"success": True} if fx.get("gated_result") else None
        R._gated_op = _fake_gated
        r = _asyncio.run(R._react(fx.get("chat_id") or "", fx.get("message_id") or "", fx.get("emoji") or "E", remove=bool(fx.get("remove"))))
        if not fx.get("chat_id") or not fx.get("message_id"):
            return "False"
        return "%s|react:%s:%s" % (r, fx.get("chat_id"), fx.get("message_id"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
