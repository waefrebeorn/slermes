"""twin for gateway/platforms/base.py:_run_processing_hook."""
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
    PY_FN = "_run_processing_hook"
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
        calls = []
        if fx.get("has_hook"):
            async def _hook():
                calls.append(1)
                if fx.get("raises"):
                    raise RuntimeError("boom")
            R.my_hook = _hook
        _aio.run(R._run_processing_hook("my_hook"))
        if not fx.get("has_hook"):
            return "none"
        return "logged" if fx.get("raises") else "called"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
