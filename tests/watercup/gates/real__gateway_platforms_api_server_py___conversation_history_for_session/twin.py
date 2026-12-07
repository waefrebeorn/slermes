"""twin for gateway/platforms/api_server.py:_conversation_history_for_session."""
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
    PY_FN = "_conversation_history_for_session"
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
        async def _ensure():
            return object()
        R._ensure_store_async = _ensure
        if fx.get("store_none"):
            R._store_beside = lambda db: None
        else:
            class _Msgs:
                async def read_conversation(self, sid):
                    if fx.get("raises"):
                        raise RuntimeError("db boom")
                    return [types.SimpleNamespace(as_openai_message=lambda mid=mid: {"id": mid}) for mid in fx.get("ids") or []]
            store = types.SimpleNamespace(aio=types.SimpleNamespace(messages=_Msgs()))
            R._store_beside = lambda db: store
        r = _aio.run(R._conversation_history_for_session(fx.get("session_id") or "s1"))
        return ",".join(str(m.get("id")) for m in r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
