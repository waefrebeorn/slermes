"""twin for gateway/platforms/api_server.py:_handle_toolsets."""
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
    PY_FN = "_handle_toolsets"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        mod = self._mod
        import hermes_cli.config as _cfg
        import hermes_cli.tools_config as _tc
        ts_stub = types.ModuleType("toolsets")
        ts_stub.resolve_toolset = lambda name, **kw: list(fx.get("tools_map", {}).get(name, []))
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
        R._api_key = "K"
        R._check_auth = lambda req: None
        seen = {}
        def _jr(payload, **kw):
            seen["payload"] = payload
            return "RESP"
        _web_stub = types.SimpleNamespace(json_response=_jr)
        saved = (mod.web, _cfg.load_config, _tc._get_platform_tools, _tc._get_effective_configurable_toolsets, _tc._toolset_has_keys, _tc.get_nous_subscription_features, sys.modules.get("toolsets"))
        try:
            mod.web = _web_stub
            _cfg.load_config = lambda: {}
            _tc._get_platform_tools = lambda cfg, platform, include_default_mcp_servers=False: list(fx.get("enabled") or [])
            _tc.get_nous_subscription_features = lambda cfg: {}
            _tc._get_effective_configurable_toolsets = lambda: [(e["name"], e.get("label", ""), e.get("desc", "")) for e in (fx.get("toolsets") or [])]
            _tc._toolset_has_keys = lambda name, cfg, features=None: False
            sys.modules["toolsets"] = ts_stub
            _aio.run(R._handle_toolsets(types.SimpleNamespace(headers={})))
            data = seen["payload"]["data"] if "data" in seen.get("payload", {}) else seen["payload"]
            parts = []
            for e in data:
                parts.append("%s:%s" % (e.get("name"), ",".join(e.get("tools") or [])))
            return ";".join(parts)
        finally:
            (mod.web, _cfg.load_config, _tc._get_platform_tools, _tc._get_effective_configurable_toolsets, _tc._toolset_has_keys, _tc.get_nous_subscription_features, _saved_ts) = saved
            if _saved_ts is None:
                sys.modules.pop("toolsets", None)
            else:
                sys.modules["toolsets"] = _saved_ts

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
