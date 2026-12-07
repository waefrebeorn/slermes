"""twin for gateway/platforms/api_server.py:_ensure_hosted_member_session."""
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
    PY_FN = "_ensure_hosted_member_session"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        mod = self._mod
        import gateway.platforms.api_server_room_dispatch as _dispatch_mod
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
        saved = _dispatch_mod._ensure_hosted_member_session
        try:
            async def _fake(adapter, dispatch):
                return fx.get("result")
            _dispatch_mod._ensure_hosted_member_session = _fake
            return _aio.run(R._ensure_hosted_member_session(types.SimpleNamespace()))
        finally:
            _dispatch_mod._ensure_hosted_member_session = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
