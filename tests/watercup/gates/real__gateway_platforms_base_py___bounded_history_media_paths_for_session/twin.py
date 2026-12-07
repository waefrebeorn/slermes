"""twin for gateway/platforms/base.py:_bounded_history_media_paths_for_session."""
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
    PY_FN = "_bounded_history_media_paths_for_session"
    C_FN = "*gw_bounded_history_core"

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
        from gateway.config import Platform as _Platform
        R.platform = _Platform.DISCORD
        R._history_media_paths_for_session = lambda key: ({"p1"} if fx.get("worker_kind") == 0 else None)
        adm = mod._HISTORY_MEDIA_LOOKUP_ADMISSION
        saved_val = adm._value
        try:
            adm._value = 1 if fx.get("admission_ok") else 0
            r = _aio.run(R._bounded_history_media_paths_for_session("k1"))
            if not fx.get("admission_ok"):
                return "none"
            return "paths" if r else "none"
        finally:
            adm._value = saved_val

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
