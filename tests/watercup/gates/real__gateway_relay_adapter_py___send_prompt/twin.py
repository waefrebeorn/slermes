"""twin for gateway/relay/adapter.py:_send_prompt."""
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
    PY_FN = "_send_prompt"
    C_FN = "_send_prompt"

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
        R._resolve_reply_to_for_send = lambda chat_id, reply_to, metadata: fx.get("resolved_reply")
        async def _fake_gated(chat_id, action, **kw):
            return {"success": True, "message_id": "m3"} if fx.get("has_transport") else None
        R._gated_op = _fake_gated
        R.descriptor = types.SimpleNamespace(supports_op=lambda op: True)
        if fx.get("has_transport"):
            async def _fake_outbound(chat_id, frame, **kw):
                return {"success": True, "message_id": "m3"}
            R._outbound = _fake_outbound
            R._transport = types.SimpleNamespace()
        else:
            R._transport = None
        r = _asyncio.run(R._send_prompt(fx.get("chat_id") or "c1", prompt_kind="clarify", text="Pick", prompt_id="p.1", options=[], reply_to="r1"))
        if r is None:
            return "none"
        return "%s|%s" % (r.success, r.error or r.message_id or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
