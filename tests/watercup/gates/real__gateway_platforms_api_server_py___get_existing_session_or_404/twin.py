"""twin for gateway/platforms/api_server.py:_get_existing_session_or_404."""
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
    PY_FN = "_get_existing_session_or_404"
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
        R._session_db_unavailable = lambda: "UNAVAIL"
        async def _ensure():
            return object()
        R._ensure_store_async = _ensure
        if fx.get("store_none"):
            R._store_beside = lambda db: None
        else:
            _row_keys = ("source", "user_id", "model", "title", "started_at", "ended_at", "end_reason", "message_count", "tool_call_count", "input_tokens", "output_tokens", "cache_read_tokens", "cache_write_tokens", "reasoning_tokens", "estimated_cost_usd", "actual_cost_usd", "api_call_count", "parent_session_id", "pinned", "archived", "hidden", "system_prompt")
            found = types.SimpleNamespace(session_id=fx.get("found_id"), model_config={}, **{k: None for k in _row_keys}) if fx.get("found_id") else None
            class _Sessions:
                async def get(self, sid):
                    return found
            R._store_beside = lambda db: types.SimpleNamespace(aio=types.SimpleNamespace(sessions=_Sessions()))
        saved = mod._error_response
        try:
            mod._error_response = lambda msg, status, **kw: "404"
            sess, err = _aio.run(R._get_existing_session_or_404(fx.get("session_id") or "s1"))
            if sess is not None:
                return "%s|none" % sess.get("id")
            return "none|%s" % err
        finally:
            mod._error_response = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
