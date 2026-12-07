"""twin for gateway/platforms/api_server.py:_handle_create_session."""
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
    PY_FN = "_handle_create_session"
    C_FN = "gw_apis_clean_runtime_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        mod = self._mod
        import gateway.platforms.api_server_bot_chat as _botchat
        import gateway.session as _gsess
        import uuid as _uuid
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
        R._session_db_unavailable = lambda: "UNAVAIL"
        async def _read_body(req):
            return (dict(fx.get("body") or {}), None)
        R._read_json_body = _read_body
        R._session_runtime_request_from_body = lambda body: dict(fx.get("runtime") or {})
        R._runtime_lock_error = lambda rr: ("LOCKERR" if fx.get("lock_err") else None)
        async def _ensure():
            return object()
        R._ensure_store_async = _ensure
        _row_keys = ("source", "user_id", "model", "title", "started_at", "ended_at", "end_reason", "message_count", "tool_call_count", "input_tokens", "output_tokens", "cache_read_tokens", "cache_write_tokens", "reasoning_tokens", "estimated_cost_usd", "actual_cost_usd", "api_call_count", "parent_session_id", "pinned", "archived", "hidden", "system_prompt")
        sess = types.SimpleNamespace(session_id=fx.get("created_id") or "GEN", model_config={}, **{k: None for k in _row_keys})
        sess.model = fx.get("created_model")
        class _Sessions:
            async def create_exclusive(self, session_id, **kw):
                if fx.get("create_raises") == "exists":
                    raise mod.SessionExists(types.SimpleNamespace(session_id=session_id))
                return sess
        R._store_beside = lambda db: types.SimpleNamespace(aio=types.SimpleNamespace(sessions=_Sessions()))
        async def _bot(adapter, body):
            return None
        seen = {}
        def _jr(payload, **kw):
            seen.update(payload=payload, status=kw.get("status", 200))
            return "RESP"
        _web_stub = types.SimpleNamespace(json_response=_jr)
        saved = (mod.web, mod._error_response, _botchat.create_peer_bot_chat, _gsess._is_path_unsafe, _uuid.uuid4)
        try:
            mod.web = _web_stub
            mod._error_response = lambda msg, status, code=None, **kw: "ERR:%s:%s" % (code, status)
            _botchat.create_peer_bot_chat = _bot
            _gsess._is_path_unsafe = lambda sid: bool(fx.get("unsafe"))
            _uuid.uuid4 = lambda: _uuid.UUID(int=0x1234567890abcdef1234567890abcdef)
            req = types.SimpleNamespace(headers={})
            r = _aio.run(R._handle_create_session(req))
            if isinstance(r, str) and r.startswith("ERR:"):
                return r
            if r == "LOCKERR":
                return "LOCKERR"
            p = seen["payload"]
            return "%s|%s|%d" % (p["session"]["id"], p["session"].get("model") or "none", seen.get("status") or 201)
        finally:
            (mod.web, mod._error_response, _botchat.create_peer_bot_chat, _gsess._is_path_unsafe, _uuid.uuid4) = saved
    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
