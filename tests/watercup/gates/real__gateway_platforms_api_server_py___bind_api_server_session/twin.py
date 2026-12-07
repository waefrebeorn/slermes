"""twin for gateway/platforms/api_server.py:_bind_api_server_session."""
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
    PY_FN = "_bind_api_server_session"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import gateway.session_context as _ctx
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
        seen = {}
        def _set_session_vars(**kw):
            seen.update(kw)
            return ["TOKENS"]
        saved = _ctx.set_session_vars
        try:
            _ctx.set_session_vars = _set_session_vars
            R._bind_api_server_session(chat_id=fx.get("chat_id") or "", session_key=fx.get("session_key") or "", session_id=fx.get("session_id") or "", profile=fx.get("profile") or "", session_history_delivery=fx.get("session_history_delivery") or "")
            return "%s|%s|%s|%s|%s|%s|%s|TOKENS" % (seen.get("platform"), seen.get("chat_id") or "", seen.get("session_key") or "", seen.get("session_id") or "", seen.get("profile") or "", seen.get("async_delivery"), seen.get("session_history_delivery") or "")
        finally:
            _ctx.set_session_vars = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
