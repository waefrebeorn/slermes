"""twin for gateway/platforms/base.py:send_image."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/base.py"
    PY_FN = "send_image"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        mod = self._mod
        class _Sub(mod.BasePlatformAdapter):
            async def connect(self):
                return True
            async def disconnect(self):
                return None
            async def get_chat_info(self, chat_id):
                return {}
            async def send(self, chat_id, content, **kw):
                return None
        R = object.__new__(_Sub)
        seen = {}
        async def _send(chat_id=None, content=None, reply_to=None, metadata=None, **kw):
            seen.update(chat_id=chat_id, content=content, reply_to=reply_to)
            return types.SimpleNamespace(success=True, link_fallback=None)
        R.send = _send
        r = _aio.run(R.send_image(fx.get("chat_id") or "", fx.get("image_url") or "", fx.get("caption"), fx.get("reply_to")))
        return "%s|%s|%s|%s" % (seen.get("chat_id") or "", seen.get("content") or "", seen.get("reply_to") or "", r.link_fallback)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
