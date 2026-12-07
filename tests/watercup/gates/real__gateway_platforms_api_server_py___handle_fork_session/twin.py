"""twin for gateway/platforms/api_server.py:_handle_fork_session."""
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
    PY_FN = "_handle_fork_session"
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
            return (None, "GETERR") if fx.get("get_err") else ({"id": sid, "title": fx.get("source_title"), "system_prompt": None}, None)
        R._get_existing_session_or_404 = _get
        async def _read(req):
            return (None, "READERR") if fx.get("read_err") else (dict(fx.get("body") or {}), None)
        R._read_json_body = _read
        async def _ensure():
            return object()
        R._ensure_store_async = _ensure
        calls = []
        class _Sess:
            async def get(self, sid):
                calls.append("get")
                return {"id": sid} if fx.get("exists") else None
            async def create(self, sid, **kw):
                calls.append("create")
                return types.SimpleNamespace(session_id=sid)
            async def end(self, sid, reason):
                calls.append("end")
            async def set_title(self, sid, title):
                calls.append("set_title")
            async def next_title_in_lineage(self, base):
                return fx.get("next_title") or (base + " fork")
        class _Msgs:
            async def read_transcript(self, sid):
                calls.append("read")
                return []
            async def replace_transcript(self, fid, rows, mode):
                calls.append("replace")
        R._store_beside = lambda db: types.SimpleNamespace(aio=types.SimpleNamespace(sessions=_Sess(), messages=_Msgs()))
        seen = {}
        def _jr(payload, **kw):
            seen["payload"] = payload
            return "RESP"
        _web_stub = types.SimpleNamespace(json_response=_jr)
        saved = (mod.web, mod._error_response)
        try:
            mod.web = _web_stub
            mod._error_response = lambda msg, status, code=None, **kw: "ERR%d:%s" % (status, code)
            req = types.SimpleNamespace(match_info={"session_id": fx.get("session_id") or "src1"}, headers={})
            r = _aio.run(R._handle_fork_session(req))
            if isinstance(r, str) and r.startswith("ERR"):
                return r
            fid = seen["payload"]["session"]["id"] if seen.get("payload") else "?"
            return "%s|%s" % (fid, ",".join(c for c in calls if c != "get"))
        finally:
            (mod.web, mod._error_response) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
