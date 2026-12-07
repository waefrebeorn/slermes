"""twin for gateway/platforms/api_server.py:_handle_health_detailed."""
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
    PY_FN = "_handle_health_detailed"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        import gateway.status as _gstatus
        import gateway.run as _grun
        mod = self._mod
        import hermes_cli.version_info as _vi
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
        R._running = True
        R._api_key = "K"
        from gateway.config import Platform as _Platform
        R.platform = _Platform.LOCAL
        R._api_server_status_payload = lambda heartbeat_at=None: {"metrics_today": fx.get("metrics_today"), "state": "connected", "last_heartbeat": 1, "pid": 1, "uptime_seconds": 1, "active_runs": 0}
        R._readiness_work_counts = lambda: (1, 2, 3)
        seen = {}
        def _jr(payload, **kw):
            seen["payload"] = payload
            return "RESP"
        _web_stub = types.SimpleNamespace(json_response=_jr)
        rt = {"gateway_state": fx.get("gateway_state"), "active_agents": 0, "platforms": {}}
        saved = (_gstatus.read_runtime_status, _gstatus.parse_active_agents, _gstatus.derive_gateway_busy, _gstatus.derive_gateway_drainable, _gstatus.normalize_updated_at, _grun._resolve_gateway_model, mod.web, _vi.get_version_info, mod.collect_runtime_readiness)
        try:
            _gstatus.read_runtime_status = lambda: rt
            _gstatus.parse_active_agents = lambda v: 0
            _gstatus.derive_gateway_busy = lambda *a, **kw: False
            _gstatus.derive_gateway_drainable = lambda *a, **kw: False
            _gstatus.normalize_updated_at = lambda v: v
            _grun._resolve_gateway_model = lambda: "m1"
            mod.web = _web_stub
            _vi.get_version_info = lambda: types.SimpleNamespace(base_version="0.21.0")
            mod.collect_runtime_readiness = lambda **kw: {"status": fx.get("readiness_status")}
            _aio.run(R._handle_health_detailed(types.SimpleNamespace(headers={}, method="GET", remote="127.0.0.1", path_qs="/health/detailed", path="/health/detailed", transport=None)))
            p = seen["payload"]
            return "%s|%s|%s|%s" % (p["status"], p["gateway_state"] or "none", p["api_server"]["metrics_today"], p["platforms"]["api_server"]["state"])
        finally:
            (_gstatus.read_runtime_status, _gstatus.parse_active_agents, _gstatus.derive_gateway_busy, _gstatus.derive_gateway_drainable, _gstatus.normalize_updated_at, _grun._resolve_gateway_model, mod.web, _vi.get_version_info, mod.collect_runtime_readiness) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
