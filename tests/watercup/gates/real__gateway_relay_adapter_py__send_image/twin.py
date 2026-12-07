"""twin for gateway/relay/adapter.py:send_image."""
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
    PY_FN = "send_image"
    C_FN = "send_image"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        import asyncio as _asyncio
        R = object.__new__(_Sub)
        async def _fake_media(chat_id, media_kind=None, source=None, source_is_path=False, caption=None, reply_to=None, metadata=None):
            if fx.get("media_result"):
                return types.SimpleNamespace(success=True, message_id=fx.get("message_id"))
            return None
        R._send_media = _fake_media
        async def _fake_send(chat_id, content, reply_to=None, metadata=None):
            return types.SimpleNamespace(success=True, message_id=fx.get("fallback_id"))
        R.send = _fake_send
        r = _asyncio.run(R.send_image(fx.get("chat_id") or "c1", fx.get("image_url") or "https://x/y.png"))
        return "%s|%s" % (r.success, r.message_id or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
