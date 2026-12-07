"""twin for gateway/platforms/base.py:play_tts."""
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
    PY_FN = "play_tts"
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
        async def _voice(chat_id=None, audio_path=None, **kw):
            seen.update(chat_id=chat_id, audio_path=audio_path)
            return "SENT"
        R.send_voice = _voice
        r = _aio.run(R.play_tts(fx.get("chat_id") or "", fx.get("audio_path") or ""))
        return "%s|%s|%s" % (seen.get("chat_id") or "", seen.get("audio_path") or "", r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
