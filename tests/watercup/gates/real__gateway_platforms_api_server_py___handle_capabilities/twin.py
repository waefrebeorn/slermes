"""twin for gateway/platforms/api_server.py:_handle_capabilities."""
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
    PY_FN = "_handle_capabilities"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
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
        R._model_name = fx.get("model_name") or ""
        R._api_key = fx.get("api_key") or ""
        R._cors_origins = ["x"] if fx.get("cors_nonempty") else []
        R.gateway_runner = types.SimpleNamespace(session_authority=object()) if fx.get("runner_authority") else None
        R._check_auth = lambda req: None
        seen = {}
        def _json_response(payload, **kw):
            seen["payload"] = payload
            return "RESP"
        _web_stub = types.SimpleNamespace(json_response=None)
        _orig_web = mod.web
        if _orig_web is None:
            mod.web = _web_stub
        saved_web = mod.web.json_response
        saved_idem = _runs._idempotency_capabilities
        try:
            mod.web.json_response = _json_response
            _runs._idempotency_capabilities = lambda adapter, store_type=None: fx.get("idem")
            _aio.run(R._handle_capabilities(types.SimpleNamespace(headers={}, method="GET", remote="127.0.0.1", path="/v1/capabilities", transport=None)))
            p = seen["payload"]
            feats = p["features"]
            return "%s|%d|%s|%d|%d" % (p["model"], 1 if p["auth"]["required"] else 0, feats.get("runs_idempotency"), 1 if feats.get("run_unknown_resolution") else 0, 1 if feats.get("cors") else 0)
        finally:
            mod.web.json_response = saved_web
            if _orig_web is None:
                mod.web = _orig_web
            _runs._idempotency_capabilities = saved_idem

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
