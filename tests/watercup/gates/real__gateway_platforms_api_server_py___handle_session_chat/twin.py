"""twin for gateway/platforms/api_server.py:_handle_session_chat."""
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
    PY_FN = "_handle_session_chat"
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
            return {"gateway_session_key": "gk1", "session_id": fx.get("session_id") or "s1", "run_kwargs": {}, "runtime_request": {}}, None
        R._prepare_session_chat = _prep
        async def _handoff(ctx):
            return "HANDOFF" if fx.get("handed_off") else None
        R._answer_through_live_bot_chat = _handoff
        async def _hist(sid):
            return []
        R._conversation_history_for_session = _hist
        async def _run_agent(**kw):
            return ({"final_response": fx.get("final_response") or "", "session_id": fx.get("session_id") or "s1"}, {})
        R._run_agent = _run_agent
        R._session_headers = lambda sid, gk: {}
        R._effective_turn_runtime = lambda rr, result, usage: {"mode": "server_agent"}
        routes_stub = types.ModuleType("gateway.platforms.api_server_openai_routes")
        routes_stub._response_status = lambda result: fx.get("status") or "ERRSTATUS"
        seen = {}
        def _jr(payload, **kw):
            seen["payload"] = payload
            return "RESP"
        _web_stub = types.SimpleNamespace(json_response=_jr)
        saved = (mod.web, sys.modules.get("gateway.platforms.api_server_openai_routes"))
        try:
            mod.web = _web_stub
            sys.modules["gateway.platforms.api_server_openai_routes"] = routes_stub
            r = _aio.run(R._handle_session_chat(types.SimpleNamespace(headers={}, method="POST", path="/api/sessions/s1/chat", path_qs="/api/sessions/s1/chat", remote="127.0.0.1", transport=None)))
            if r == "LIMITED":
                return "LIMITED"
            if r == "PREPERR":
                return "PREPERR"
            if r == "HANDOFF":
                return "HANDOFF"
            p = seen["payload"]
            return "%s|%s|%s" % (p["status"], p["session_id"], p["message"]["content"])
        finally:
            mod.web = saved[0]
            if saved[1] is None:
                sys.modules.pop("gateway.platforms.api_server_openai_routes", None)
            else:
                sys.modules["gateway.platforms.api_server_openai_routes"] = saved[1]

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
