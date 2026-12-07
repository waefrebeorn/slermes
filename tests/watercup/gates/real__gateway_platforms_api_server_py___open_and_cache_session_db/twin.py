"""twin for gateway/platforms/api_server.py:_open_and_cache_session_db."""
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
    PY_FN = "_open_and_cache_session_db"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import contextlib as _cl
        import gateway.platforms.api_server_store as _store_mod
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
        R.gateway_runner = None
        import threading as _th
        R._home_stores = {}
        R._session_db_cache_lock = _th.Lock()
        R._session_db_cache_closed = bool(fx.get("cache_closed"))
        ready_calls = []
        def _ready():
            ready_calls.append(1)
        cached_store = types.SimpleNamespace(ready=_ready)
        if fx.get("already_cached"):
            R._home_stores[str(fx.get("home") or "")] = cached_store
        pa_stub = types.ModuleType("persistence_assembly")
        new_store = types.SimpleNamespace(ready=_ready)
        pa_stub.open_persistence = lambda scope=None, eager=False: new_store
        pa_stub.profile_scope = lambda home: _cl.nullcontext()
        saved_pa = sys.modules.get("persistence_assembly")
        try:
            sys.modules["persistence_assembly"] = pa_stub
            r = R._open_and_cache_session_db(fx.get("home") or "")
            if r is None:
                return "none"
            return "cached" if ready_calls else "opened"
        finally:
            if saved_pa is None:
                sys.modules.pop("persistence_assembly", None)
            else:
                sys.modules["persistence_assembly"] = saved_pa

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
