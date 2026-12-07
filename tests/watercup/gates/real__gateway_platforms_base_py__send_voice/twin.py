"""twin for gateway/platforms/base.py:send_voice."""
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
    PY_FN = "send_voice"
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
        async def _fb(method, kind, path, chat_id, caption, reply_to, metadata, **kw):
            seen.update(method=method, kind=kind, path=path, chat_id=chat_id, caption=caption, reply_to=reply_to)
            return "FB"
        R._send_media_fallback_notice = _fb
        _aio.run(R.send_voice(fx.get("chat_id") or "", fx.get("audio_path") or "", fx.get("caption"), fx.get("reply_to")))
        return "%s|%s|%s|%s|%s|%s" % (seen.get("method"), seen.get("kind"), seen.get("path") or "", seen.get("chat_id") or "", seen.get("caption") or "", seen.get("reply_to") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
