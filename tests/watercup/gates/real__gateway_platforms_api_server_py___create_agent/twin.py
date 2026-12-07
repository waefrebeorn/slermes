"""twin for gateway/platforms/api_server.py:_create_agent."""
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
    PY_FN = "_create_agent"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import gateway.run as _grun
        import hermes_cli.tools_config as _tcfg
        import agent.primary_auth_fallback as _pauth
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
        R._model_name = fx.get("model_name") or ""
        R._session_model_override_for = lambda key: fx.get("session_override")
        R._select_agent_runtime = lambda runtime_kwargs, model, **kw: (fx.get("model") or model, kw.get("session_override"), fx.get("req_model"), fx.get("req_provider"))
        R._ensure_store = lambda: object()
        R._memory_sessions = types.SimpleNamespace(checkout=lambda sid: fx.get("memory_obj"))
        class _FakeAgent:
            def __init__(self, **kw):
                _agent_kwargs_seen.update(kw)
                self.model = kw.get("model")
                self.provider = kw.get("provider") or ""
        run_stub = types.ModuleType("run_agent")
        run_stub.AIAgent = _FakeAgent
        pauth_stub = types.ModuleType("agent.primary_auth_fallback")
        pauth_stub.RUNTIME_KEY = "_pf_runtime"
        pauth_stub.route_snapshot = lambda kw: fx.get("route_snapshot")
        pauth_stub.failure_for_route = lambda failure, route, kw: fx.get("route_failure")
        pauth_stub.attach_primary_auth_failure = lambda agent, failure: _attach_seen.append(failure)
        _attach_seen = []
        store_stub = types.ModuleType("gateway.platforms.api_server_store")
        saved = (sys.modules.get("run_agent"), sys.modules.get("agent.primary_auth_fallback"), _grun._checkpoint_agent_kwargs, _grun._current_max_iterations, _grun._resolve_runtime_agent_kwargs, _grun._resolve_gateway_model, _grun._load_gateway_config, _grun.GatewayRunner._load_reasoning_config, _grun.GatewayRunner._load_fallback_model, _tcfg._get_platform_tools, mod.resolve_display_setting, store_stub.adapter_persistence if hasattr(store_stub, "adapter_persistence") else None)
        _agent_kwargs_seen = {}
        try:
            sys.modules["run_agent"] = run_stub
            sys.modules["agent.primary_auth_fallback"] = pauth_stub
            _grun._checkpoint_agent_kwargs = lambda cfg: {}
            _grun._current_max_iterations = lambda: int(fx.get("max_iterations") or 0)
            _grun._resolve_runtime_agent_kwargs = lambda *a, **kw: dict(fx.get("runtime_kwargs") or {})
            _grun._resolve_gateway_model = lambda: fx.get("gateway_model") or ""
            _grun._load_gateway_config = lambda: {}
            _grun.GatewayRunner._load_reasoning_config = staticmethod(lambda model: fx.get("reasoning_config"))
            _grun.GatewayRunner._load_fallback_model = staticmethod(lambda: fx.get("fallback_model"))
            _tcfg._get_platform_tools = lambda cfg, platform, **kw: list(fx.get("toolsets") or [])
            mod.resolve_display_setting = lambda cfg, platform, key, default: True
            _store_saved = sys.modules.get("gateway.platforms.api_server_store")
            store_stub.adapter_persistence = lambda adapter: fx.get("persistence_obj")
            sys.modules["gateway.platforms.api_server_store"] = store_stub
            agent = R._create_agent(gateway_session_key=fx.get("gateway_session_key"))
            kw = _agent_kwargs_seen
            return "%s|%s|%s|%s|%s" % (kw.get("model") or "", kw.get("provider") or "", kw.get("max_iterations"), ",".join(kw.get("enabled_toolsets") or []), agent._hermes_api_runtime.get("route_source") or "")
        finally:
            if saved[0] is None:
                sys.modules.pop("run_agent", None)
            else:
                sys.modules["run_agent"] = saved[0]
            if saved[1] is None:
                sys.modules.pop("agent.primary_auth_fallback", None)
            else:
                sys.modules["agent.primary_aut" + "h_fallback"] = saved[1]
            (_grun._checkpoint_agent_kwargs, _grun._current_max_iterations, _grun._resolve_runtime_agent_kwargs, _grun._resolve_gateway_model, _grun._load_gateway_config, _grun.GatewayRunner._load_reasoning_config, _grun.GatewayRunner._load_fallback_model, _tcfg._get_platform_tools, mod.resolve_display_setting, _x) = saved[2:]
            if _store_saved is None:
                sys.modules.pop("gateway.platforms.api_server_store", None)
            else:
                sys.modules["gateway.platforms.api_server_store"] = _store_saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
