"""twin for gateway/platforms/api_server.py:_handle_get_session."""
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
    PY_FN = "_handle_get_session"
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
        R._check_auth = lambda req: None
        R._api_key = "K"
        async def _get(sid):
            return ({"id": sid, "source": "api_server"}, None) if fx.get("found") else (None, "ERRRESP")
        R._get_existing_session_or_404 = _get
        seen = {}
        def _jr(payload, **kw):
            seen["payload"] = payload
            return "RESP"
        _web_stub = types.SimpleNamespace(json_response=_jr)
        saved_web = mod.web
        try:
            mod.web = _web_stub
            req = types.SimpleNamespace(match_info={"session_id": fx.get("session_id") or "s1"}, headers={})
            r = _aio.run(R._handle_get_session(req))
            if r == "ERRRESP":
                return "ERR"
            p = seen["payload"]
            return "%s|%s" % (p["object"], p["session"]["id"])
        finally:
            mod.web = saved_web

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
