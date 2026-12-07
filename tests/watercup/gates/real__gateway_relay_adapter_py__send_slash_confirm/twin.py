"""twin for gateway/relay/adapter.py:send_slash_confirm."""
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
    PY_FN = "send_slash_confirm"
    C_FN = "send_slash_confirm"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import asyncio as _asyncio
        R = object.__new__(_Sub)
        async def _fake_mint(kind, state, chat_id, *a, **kw):
            return types.SimpleNamespace(success=True, message_id="m9")
        R._mint_and_send_prompt = _fake_mint
        saved_t = mod.t
        try:
            mod.t = lambda key: key
            r = _asyncio.run(R.send_slash_confirm(fx.get("chat_id") or "c1", "Title", "Msg", "s1", "cid1"))
            return "slash_confirm|%s" % r.success
        finally:
            mod.t = saved_t

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
