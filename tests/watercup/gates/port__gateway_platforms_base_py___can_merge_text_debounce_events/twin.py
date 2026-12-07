"""twin for gateway/platforms/base.py:_can_merge_text_debounce_events."""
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
    PY_FN = "_can_merge_text_debounce_events"
    C_FN = "gw_can_merge_core"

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
        existing = types.SimpleNamespace(same_burst_sender=lambda e: bool(fx.get("same_burst")), reply_context_conflicts=lambda e: bool(fx.get("conflict")))
        return "1" if R._can_merge_text_debounce_events(existing, object()) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
