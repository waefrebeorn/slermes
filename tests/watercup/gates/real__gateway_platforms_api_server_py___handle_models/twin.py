"""twin for gateway/platforms/api_server.py:_handle_models."""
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
    PY_FN = "_handle_models"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        import time as _time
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
        R._model_name = fx.get("model_name") or ""
        R._api_key = "K"
        R._check_auth = lambda req: None
        R._model_routes = dict(fx.get("routes") or {})
        R._resolve_model_name = lambda explicit: fx.get("model_name") or ""
        seen = {}
        def _jr(payload, **kw):
            seen["payload"] = payload
            return "RESP"
        _web_stub = types.SimpleNamespace(json_response=_jr)
        saved_web = mod.web
        saved_time = _time.time
        tok = mod._api_request_profile.set(fx.get("profile"))
        try:
            mod.web = _web_stub
            _time.time = lambda: 1700000000
            _aio.run(R._handle_models(types.SimpleNamespace(headers={})))
            data = seen["payload"]["data"]
            return ",".join("%s=%s" % (m["id"], m["root"]) for m in data)
        finally:
            mod.web = saved_web
            _time.time = saved_time
            mod._api_request_profile.reset(tok)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
