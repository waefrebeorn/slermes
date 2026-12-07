"""twin for gateway/platforms/base.py:_schedule_ephemeral_delete."""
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
    PY_FN = "_schedule_ephemeral_delete"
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
        from gateway.config import Platform as _Platform
        R.platform = _Platform.DISCORD
        seen = []
        async def _del(chat_id=None, message_id=None, **kw):
            seen.append((chat_id, message_id))
        R.delete_message = _del
        delays = []
        async def _sleep(d):
            delays.append(d)
        async def _main():
            saved_sleep = _aio.sleep
            _aio.sleep = _sleep
            try:
                R._schedule_ephemeral_delete(fx.get("chat_id") or "c1", fx.get("message_id") or "m1", int(fx.get("ttl") or 0))
                await _aio.sleep(0)
            finally:
                _aio.sleep = saved_sleep
        _aio.run(_main())
        return "deleted|%d" % (delays[0] if delays else -1)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
