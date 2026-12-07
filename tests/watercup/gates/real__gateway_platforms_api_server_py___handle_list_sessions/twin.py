"""twin for gateway/platforms/api_server.py:_handle_list_sessions."""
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
    PY_FN = "_handle_list_sessions"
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
        async def _ensure():
            return object()
        R._ensure_store_async = _ensure
        _row_keys = ("source", "user_id", "model", "title", "started_at", "ended_at", "end_reason", "message_count", "tool_call_count", "input_tokens", "output_tokens", "cache_read_tokens", "cache_write_tokens", "reasoning_tokens", "estimated_cost_usd", "actual_cost_usd", "api_call_count", "parent_session_id", "pinned", "archived", "hidden", "system_prompt")
        def _entry(sid, title):
            sess = types.SimpleNamespace(session_id=sid, model_config={}, **{k: None for k in _row_keys})
            sess.title = title
            return types.SimpleNamespace(session=sess, last_active="t", preview="p", lineage_root_id=None)
        class _Sessions:
            async def list_sessions(self, query, window):
                return [_entry(sid, title) for sid, title in (fx.get("entries") or [])]
        if fx.get("store_none"):
            R._store_beside = lambda db: None
        else:
            R._store_beside = lambda db: types.SimpleNamespace(aio=types.SimpleNamespace(sessions=_Sessions()))
        seen = {}
        def _jr(payload, **kw):
            seen["payload"] = payload
            return "RESP"
        _web_stub = types.SimpleNamespace(json_response=_jr)
        saved_web = mod.web
        try:
            mod.web = _web_stub
            req = types.SimpleNamespace(query=dict(fx.get("query") or {}), headers={})
            r = _aio.run(R._handle_list_sessions(req))
            if r == "UNAVAIL":
                return "UNAVAIL"
            data = seen["payload"]["data"]
            return ",".join(str(s.get("id")) for s in data)
        finally:
            mod.web = saved_web

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
