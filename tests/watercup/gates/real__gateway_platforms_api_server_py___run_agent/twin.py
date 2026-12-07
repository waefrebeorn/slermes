"""twin for gateway/platforms/api_server.py:_run_agent."""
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
    PY_FN = "_run_agent"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        import contextlib as _cl
        mod = self._mod
        import gateway.platforms.api_server_runs as _runs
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
        from gateway.config import Platform as _Platform
        R.platform = _Platform.LOCAL
        R.gateway_runner = None
        R._pending_agent_requests = 0
        R._inflight_agent_runs = 0
        R._active_run_agents = {}
        R._shutdown_interruptible_agents = {}
        calls = []
        R._profile_scope = lambda profile: _cl.nullcontext()
        R._bind_api_server_session = lambda **kw: calls.append("bind") or ["TOK"]
        class _FakeAgent:
            def run_conversation(self, **kw):
                calls.append("run")
                return {"final_response": fx.get("final_response") or "hi", "session_id": fx.get("session_id") or "s1"}
        fake_agent = _FakeAgent()
        def _create(**kw):
            calls.append("create")
            return fake_agent
        R._create_agent = _create
        R._finish_turn_result = lambda agent, result, session_id, **kw: (result, {"total_tokens": fx.get("usage_total")})
        R._memory_sessions = types.SimpleNamespace(checkin=lambda agent: calls.append("checkin"), checkout=lambda sid: None)
        R._record_api_metrics = lambda usage, elapsed: calls.append("metrics")
        notif_stub = types.ModuleType("agent.notification_presentation")
        notif_stub.notification_turn = lambda agent, muted=False, session_id="": _cl.nullcontext()
        warn_stub = types.ModuleType("gateway.warning_notifications")
        warn_stub.diagnostic_turn_muted = lambda meta, platform: False
        ctx_stub = types.ModuleType("gateway.session_context")
        ctx_stub.clear_session_vars = lambda tokens: calls.append("clear")
        saved_mods = {name: sys.modules.get(name) for name in ("agent.notification_presentation", "gateway.warning_notifications", "gateway.session_context")}
        saved = (mod._publish_turn_process_ownership, mod._clear_turn_process_ownership, _runs._submit_api_worker)
        async def _submit(loop, fn):
            return fn()
        try:
            sys.modules["agent.notification_presentation"] = notif_stub
            sys.modules["gateway.warning_notifications"] = warn_stub
            sys.modules["gateway.session_context"] = ctx_stub
            mod._publish_turn_process_ownership = lambda agent, tid: calls.append("publish")
            mod._clear_turn_process_ownership = lambda agent: calls.append("clearown")
            _runs._submit_api_worker = _submit
            result, usage = _aio.run(R._run_agent(fx.get("user_message") or "hello", [], session_id=fx.get("session_id") or "s1"))
            return "%s|%s|%s" % (result.get("final_response") or "", (usage or {}).get("total_tokens"), ",".join(calls))
        finally:
            (mod._publish_turn_process_ownership, mod._clear_turn_process_ownership, _runs._submit_api_worker) = saved
            for _name, _saved in saved_mods.items():
                if _saved is None:
                    sys.modules.pop(_name, None)
                else:
                    sys.modules[_name] = _saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
