"""twin for gateway/platforms/api_server.py:connect."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/api_server.py"
    PY_FN = "connect"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        mod = self._mod
        class _Sub(mod.APIServerAdapter):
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
        R.platform = _Platform.LOCAL
        import threading as _th
        R._session_db_cache_lock = _th.Lock()
        R._session_db_cache_closed = True
        R._api_key_passes_startup_guard = lambda: bool(fx.get("guard_ok"))
        R.connect = mod.APIServerAdapter.connect.__get__(R)
        seen = {}
        def _fatal(code, message, retryable=False):
            seen["code"] = code
        R._set_fatal_error = _fatal
        saved = mod.AIOHTTP_AVAILABLE
        try:
            mod.AIOHTTP_AVAILABLE = bool(fx.get("aiohttp_available"))
            r = _aio.run(R.connect())
            if not fx.get("aiohttp_available"):
                return "False"
            if fx.get("guard_ok"):
                return "True"
            return "fatal:%s" % (seen.get("code") or "?")
        finally:
            mod.AIOHTTP_AVAILABLE = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
