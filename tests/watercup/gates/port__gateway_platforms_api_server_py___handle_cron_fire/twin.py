"""twin for gateway/platforms/api_server.py:_handle_cron_fire."""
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
    PY_FN = "_handle_cron_fire"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        import hermes_cli.config as _cfg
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
        from gateway.config import Platform as _Platform
        R.platform = _Platform.LOCAL
        R._pending_agent_requests = 0
        R._draining_response = lambda: ("DRAIN" if fx.get("draining") else None)
        verify_stub = types.ModuleType("plugins.cron_providers.chronos.verify")
        async def _verifier(**kw):
            return None if fx.get("claims_none") else {"job_id": "x"}
        verify_stub.get_fire_verifier = lambda: _verifier
        estop_stub = types.ModuleType("agent.estop")
        estop_stub.check_paused = lambda: bool(fx.get("estop"))
        seen = {}
        def _jr(payload, **kw):
            seen.update(payload=payload, status=kw.get("status", 200))
            return "RESP"
        _web_stub = types.SimpleNamespace(json_response=_jr)
        saved = (mod.web, _cfg.load_config, _cfg.cfg_get, sys.modules.get("plugins.cron_providers.chronos.verify"), sys.modules.get("agent.estop"))
        class _Req:
            headers = {"Authorization": "Bearer tok"}
            method = "POST"
            path = "/api/cron/fire"
            path_qs = "/api/cron/fire"
            remote = "127.0.0.1"
            transport = None
            async def json(self):
                return dict(fx.get("body") or {})
        try:
            mod.web = _web_stub
            _cfg.load_config = lambda: {}
            _cfg.cfg_get = lambda cfg, *path, default=None: default
            sys.modules["plugins.cron_providers.chronos.verify"] = verify_stub
            sys.modules["agent.estop"] = estop_stub
            r = _aio.run(R._handle_cron_fire(_Req()))
            if r == "DRAIN":
                return "DRAIN"
            return "%d" % (seen.get("status") or 0)
        finally:
            (mod.web, _cfg.load_config, _cfg.cfg_get, _sv, _se) = saved
            if _sv is None:
                sys.modules.pop("plugins.cron_providers.chronos.verify", None)
            else:
                sys.modules["plugins.cron_providers.chronos.verify"] = _sv
            if _se is None:
                sys.modules.pop("agent.estop", None)
            else:
                sys.modules["agent.estop"] = _se

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
