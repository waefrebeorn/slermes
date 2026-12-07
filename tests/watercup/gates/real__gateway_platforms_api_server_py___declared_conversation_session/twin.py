"""twin for gateway/platforms/api_server.py:_declared_conversation_session."""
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
    PY_FN = "_declared_conversation_session"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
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
        R.gateway_runner = None
        R._SESSION_SOURCE = "api_server"
        R._ensure_store = lambda: object()
        if fx.get("beside_none"):
            R._store_beside = lambda db: None
        else:
            routing = types.SimpleNamespace(latest_session_for_peer=lambda source=None, session_key=None: (types.SimpleNamespace(session=types.SimpleNamespace(session_id=fx.get("found"))) if fx.get("found") else None))
            R._store_beside = lambda db: types.SimpleNamespace(routing=routing)
        r = R._declared_conversation_session(fx.get("key"))
        return r if r else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
