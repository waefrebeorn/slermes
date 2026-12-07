"""twin for gateway/platforms/api_server.py:_handle_session_model_lock."""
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
    PY_FN = "_handle_session_model_lock"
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
            return (None, "GETERR") if fx.get("get_err") else ({"id": sid}, None)
        R._get_existing_session_or_404 = _get
        async def _read(req):
            return (dict(fx.get("body") or {}), None)
        R._read_json_body = _read
        R._session_runtime_request_from_body = lambda body: dict(fx.get("runtime") or {})
        R._runtime_lock_error = lambda rr: ("LOCKERR" if fx.get("lock_err") else None)
        R._persist_session_runtime_lock = lambda sid, rr: bool(fx.get("persist_ok"))
        seen = {}
        def _jr(payload, **kw):
            seen["payload"] = payload
            return "RESP"
        _web_stub = types.SimpleNamespace(json_response=_jr)
        saved = (mod.web, mod._error_response)
        try:
            mod.web = _web_stub
            mod._error_response = lambda msg, status, code=None, **kw: "ERR%d" % status
            req = types.SimpleNamespace(match_info={"session_id": fx.get("session_id") or "s1"}, headers={})
            r = _aio.run(R._handle_session_model_lock(req))
            if r == "GETERR":
                return "GETERR"
            if r == "LOCKERR":
                return "LOCKERR"
            if isinstance(r, str) and r.startswith("ERR"):
                return r
            p = seen["payload"]
            return "locked|%s" % (p.get("model") or p.get("session", {}).get("model") or "ok")
        finally:
            (mod.web, mod._error_response) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
