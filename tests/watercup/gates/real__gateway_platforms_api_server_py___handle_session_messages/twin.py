"""twin for gateway/platforms/api_server.py:_handle_session_messages."""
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
    PY_FN = "_handle_session_messages"
    C_FN = '_handle_session_messages'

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
        async def _ensure():
            return object()
        R._ensure_store_async = _ensure
        class _Msgs:
            # the store now pages: read_session_messages_response calls read_transcript_page and
            # reads page.rows / page.has_more / page.next_cursor (the older read_transcript is
            # gone, and the stub surfaced as AttributeError instead of a verdict)
            async def read_transcript_page(self, sid, read):
                ids = list(fx.get("msg_ids") or [])
                if getattr(read, "latest", False):
                    ids = list(reversed(ids))
                return types.SimpleNamespace(
                    rows=[types.SimpleNamespace(as_wire_row=lambda mid=mid: {"id": mid, "role": "user", "content": "x"}) for mid in ids],
                    has_more=False,
                    next_cursor=None,
                )
        class _Lin:
            async def resolve_resume_target(self, sid):
                return fx.get("resolved_id") or sid
        R._store_beside = lambda db: types.SimpleNamespace(aio=types.SimpleNamespace(messages=_Msgs(), lineage=_Lin()))
        seen = {}
        def _jr(payload, **kw):
            seen["payload"] = payload
            return "RESP"
        _web_stub = types.SimpleNamespace(json_response=_jr)
        saved = (mod.web, mod._error_response)
        try:
            mod.web = _web_stub
            mod._error_response = lambda msg, status, code=None, **kw: "ERR400:" + str(code)
            req = types.SimpleNamespace(match_info={"session_id": fx.get("session_id") or "s1"}, query=dict(fx.get("query") or {}), headers={})
            r = _aio.run(R._handle_session_messages(req))
            if r == "GETERR":
                return "GETERR"
            if isinstance(r, str) and r.startswith("ERR400:"):
                return r
            p = seen["payload"]
            pg = p["pagination"]
            return "%s|%d|%d|%s" % (p["session_id"], pg["limit"], pg["offset"], pg["order"])
        finally:
            (mod.web, mod._error_response) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
