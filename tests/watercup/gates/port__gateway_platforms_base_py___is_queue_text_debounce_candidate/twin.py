"""twin for gateway/platforms/base.py:_is_queue_text_debounce_candidate."""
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
    PY_FN = "_is_queue_text_debounce_candidate"
    C_FN = "gw_debounce_candidate_core"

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
        from gateway.config import Platform as _Platform
        R.platform = _Platform.DISCORD
        R._busy_text_mode = fx.get("mode") or "interrupt"
        from gateway.platforms.base import MessageType as _MT
        ev = types.SimpleNamespace(message_type=_MT.TEXT if fx.get("is_text") else _MT.PHOTO, internal=bool(fx.get("internal")), text=fx.get("text"), is_command=lambda: bool(fx.get("is_command")))
        return "1" if R._is_queue_text_debounce_candidate(ev) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
