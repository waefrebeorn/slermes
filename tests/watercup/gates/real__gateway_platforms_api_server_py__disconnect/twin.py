"""twin for gateway/platforms/api_server.py:disconnect."""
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
    PY_FN = "disconnect"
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
        calls = []
        R._mark_disconnected = lambda: calls.append("marked")
        import threading as _th
        R._session_db_cache_lock = _th.Lock()
        R._home_stores = {}
        async def _site_stop():
            calls.append("site_stopped")
        R._site = types.SimpleNamespace(stop=_site_stop)
        from gateway.config import Platform as _Platform
        R.platform = _Platform.LOCAL
        R._runner = None
        R._memory_sessions = types.SimpleNamespace(close_all=lambda: None)
        import gateway.platforms.api_server_runs as _runs
        import gateway.platforms.api_server_store as _store_mod
        _runs._close_run_state = lambda adapter: None
        _store_mod.close_cached_stores = lambda adapter: None
        R._session_db_cache_closed = False
        def _close():
            calls.append("closed")
        stores = [types.SimpleNamespace(close=_close) for _i in range(int(fx.get("store_count") or 0))]
        R._response_store = stores[0] if stores else None
        R._response_stores = {"k%d" % i: s for i, s in enumerate(stores[1:], 1)}
        R.disconnect = mod.APIServerAdapter.disconnect.__get__(R)
        _aio.run(R.disconnect())
        return "%s|%s|%d" % (calls[0] if calls else "none", "closed" if calls.count("closed") else "none", calls.count("closed"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
