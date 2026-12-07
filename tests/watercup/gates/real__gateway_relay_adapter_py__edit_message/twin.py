"""twin for gateway/relay/adapter.py:edit_message."""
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
    PY_FN = "edit_message"
    C_FN = "edit_message"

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
        R._text_metadata = lambda chat_id, metadata=None: dict(metadata or {})
        if fx.get("has_transport"):
            async def _fake_outbound(chat_id, frame, **kw):
                return {"success": bool(fx.get("outbound_success")), "message_id": fx.get("message_id")}
            R._outbound = _fake_outbound
            R._transport = types.SimpleNamespace()
        else:
            R._transport = None
        r = _asyncio.run(R.edit_message(fx.get("chat_id") or "c1", fx.get("message_id") or "m1", fx.get("content") or "edited"))
        return "%s|%s" % (r.success, r.error or r.message_id or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
