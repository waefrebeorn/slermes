"""twin for gateway/platforms/api_server.py:_handle_session_chat_stream."""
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
    PY_FN = "_handle_session_chat_stream"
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
        R._pending_agent_requests = 0
        import gateway.platforms.api_server_runs as _runs
        _runs._uses_room_run_auth = lambda adapter, request: False
        R._api_key = "K"
        R._concurrency_limited_response = lambda: ("LIMITED" if fx.get("limited") else None)
        async def _prep(req):
            if fx.get("prep_err"):
                return None, "PREPERR"
            return {"gateway_session_key": "gk1", "session_id": "s1", "user_message": "hi", "runtime_request": {}, "run_kwargs": {}}, None
        R._prepare_session_chat = _prep
        async def _stream_handoff(req, ctx):
            return "HANDOFF" if fx.get("handed_off") else None
        R._stream_through_live_bot_chat = _stream_handoff
        async def _prep_sse(req, sid, gk):
            return types.SimpleNamespace(write=lambda data: None)
        R._prepare_sse_response = _prep_sse
        R._sanitize_runtime_metadata = lambda **kw: {}
        async def _run_agent(**kw):
            return ({"final_response": "hi"}, {})
        R._run_agent = _run_agent
        r = _aio.run(R._handle_session_chat_stream(types.SimpleNamespace(headers={}, method="POST", path="/api/sessions/s1/chat", path_qs="/api/sessions/s1/chat", remote="127.0.0.1", transport=None)))
        return r if isinstance(r, str) else "STREAM"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
