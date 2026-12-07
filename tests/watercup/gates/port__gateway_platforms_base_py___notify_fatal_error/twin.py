"""twin for gateway/platforms/base.py:_notify_fatal_error."""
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
    PY_FN = "_notify_fatal_error"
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
        called = []
        if fx.get("handler") == "sync":
            def _h(adapter):
                called.append(1)
        elif fx.get("handler") == "async":
            async def _h(adapter):
                called.append(1)
        else:
            _h = None
        R._fatal_error_handler = _h
        _aio.run(R._notify_fatal_error())
        return "called" if called else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
