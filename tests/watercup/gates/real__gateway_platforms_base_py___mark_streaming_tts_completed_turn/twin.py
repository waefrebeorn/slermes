"""twin for gateway/platforms/base.py:_mark_streaming_tts_completed_turn."""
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
    PY_FN = "_mark_streaming_tts_completed_turn"
    C_FN = "gw_turn_key_core"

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
        before = set(fx.get("completed") or [])
        R._streaming_tts_completed_turns = set(before)
        marker = fx.get("marker") if fx.get("marker_present") else None
        R._mark_streaming_tts_completed_turn(fx.get("session_key"), marker)
        after = R._streaming_tts_completed_turns
        return "added" if after - before else "same"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
