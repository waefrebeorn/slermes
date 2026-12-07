"""twin for gateway/platforms/base.py:_should_auto_tts_for_chat."""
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
    PY_FN = "_should_auto_tts_for_chat"
    C_FN = "gw_auto_tts_chat_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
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
        R._auto_tts_enabled_chats = set(fx.get("enabled") or [])
        R._auto_tts_disabled_chats = set(fx.get("disabled") or [])
        R._auto_tts_default = bool(fx.get("default_on"))
        return "1" if R._should_auto_tts_for_chat(fx.get("chat_id") or "") else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
