"""twin for gateway/platforms/api_server.py:_bind_declared_conversation."""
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
    PY_FN = "_bind_declared_conversation"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import gateway.config as _gc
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
        R._SESSION_SOURCE = "api_server"
        R._ensure_store = lambda: object()
        calls = []
        if fx.get("store_present"):
            existing = types.SimpleNamespace(session_key=fx.get("current_key")) if fx.get("current_key") is not None else None
            routing = types.SimpleNamespace(record_session_peer=lambda sid, source=None, session_key=None, include_compression_ancestors=False: calls.append((sid, session_key, include_compression_ancestors)))
            store = types.SimpleNamespace(sessions=types.SimpleNamespace(get=lambda sid: existing), routing=routing)
            R._store_beside = lambda db: store
        else:
            R._store_beside = lambda db: None
        R._bind_declared_conversation(fx.get("sid"), fx.get("key"))
        if calls:
            return "bound"
        key = (fx.get("key") or "").strip()
        sid = str(fx.get("sid") or "").strip()
        if not key or not sid or not fx.get("store_present"):
            return "none"
        return "refused"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
