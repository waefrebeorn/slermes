"""twin for gateway/platforms/api_server.py:_handle_patch_session."""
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
    PY_FN = "_handle_patch_session"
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
        R._session_db_unavailable = lambda: "UNAVAIL"
        async def _get(sid):
            return (None, "GETERR") if fx.get("get_err") else ({"id": sid}, None)
        R._get_existing_session_or_404 = _get
        async def _read(req):
            return (None, "READERR") if fx.get("read_err") else (dict(fx.get("body") or {}), None)
        R._read_json_body = _read
        async def _ensure():
            return object()
        R._ensure_store_async = _ensure
        calls = []
        _row_keys = ("source", "user_id", "model", "title", "started_at", "ended_at", "end_reason", "message_count", "tool_call_count", "input_tokens", "output_tokens", "cache_read_tokens", "cache_write_tokens", "reasoning_tokens", "estimated_cost_usd", "actual_cost_usd", "api_call_count", "parent_session_id", "pinned", "archived", "hidden", "system_prompt")
        upd = types.SimpleNamespace(session_id=fx.get("session_id") or "s1", model_config={}, **{k: None for k in _row_keys})
        class _Sess:
            async def set_title(self, sid, title):
                calls.append("set_title")
            async def set_archived(self, sid, val):
                calls.append("set_archived")
                return types.SimpleNamespace(archived_ids=[])
            async def set_hidden(self, sid, val):
                calls.append("set_hidden")
            async def set_pinned(self, sid, val):
                calls.append("set_pinned")
            async def set_read(self, sid, read=None):
                calls.append("set_read")
            async def end(self, sid, reason):
                calls.append("end")
            async def get(self, sid):
                return upd
        store = types.SimpleNamespace(aio=types.SimpleNamespace(sessions=_Sess()), scope=types.SimpleNamespace(profile_dir="/tmp/h"))
        R._store_beside = lambda db: (None if fx.get("store_none") else store)
        ret_stub = types.ModuleType("session_retention")
        ret_stub.emit_session_deleted = lambda *a, **kw: None
        saved_ret = sys.modules.get("session_retention")
        seen = {}
        def _jr(payload, **kw):
            seen["payload"] = payload
            return "RESP"
        _web_stub = types.SimpleNamespace(json_response=_jr)
        saved = (mod.web, mod._error_response)
        try:
            mod.web = _web_stub
            sys.modules["session_retention"] = ret_stub
            mod._error_response = lambda msg, status, code=None, **kw: "ERR400:" + str(code) + ":" + str(msg)
            req = types.SimpleNamespace(match_info={"session_id": fx.get("session_id") or "s1"}, headers={})
            r = _aio.run(R._handle_patch_session(req))
            if r == "GETERR":
                return "GETERR"
            if r == "READERR":
                return "READERR"
            if r == "UNAVAIL":
                return "UNAVAIL"
            if isinstance(r, str) and r.startswith("ERR400:"):
                return r
            return ",".join(calls)
        finally:
            (mod.web, mod._error_response) = saved
            if saved_ret is None:
                sys.modules.pop("session_retention", None)
            else:
                sys.modules["session_retention"] = saved_ret

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
