"""twin for gateway/relay/adapter.py:send_clarify."""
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
    PY_FN = "send_clarify"
    C_FN = "send_clarify"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import asyncio as _asyncio
        R = object.__new__(_Sub)
        R.descriptor = types.SimpleNamespace(supports_op=lambda op: bool(fx.get("supports_prompt_op")))
        R.max_message_length_for_chat = lambda chat_id: 4096
        R.message_len_fn_for_chat = lambda chat_id: len
        async def _fake_mint(kind, state, chat_id, *a, **kw):
            return types.SimpleNamespace(success=True, message_id="m8")
        R._mint_and_send_prompt = _fake_mint
        calls = []
        async def _fake_send(chat_id, content, reply_to=None, metadata=None):
            calls.append(content)
            return types.SimpleNamespace(success=True, message_id="fb1")
        R.send = _fake_send
        saved_t = mod.t
        try:
            mod.t = lambda key: "Other"
            r = _asyncio.run(R.send_clarify(fx.get("chat_id") or "c1", fx.get("question") or "Pick", fx.get("choices"), "cid1", "s1"))
            if calls:
                return "fallback|%d" % (1 if "Pick" in calls[0] else 0)
            return "minted|%s" % r.success
        finally:
            mod.t = saved_t

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
