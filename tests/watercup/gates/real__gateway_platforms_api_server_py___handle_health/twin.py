"""twin for gateway/platforms/api_server.py:_handle_health."""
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
    PY_FN = "_handle_health"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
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
        R._api_key = "K"
        R._check_auth = lambda req: None
        seen = {}
        def _jr(payload, **kw):
            seen["payload"] = payload
            return "RESP"
        _web_stub = types.SimpleNamespace(json_response=_jr)
        saved_web = mod.web
        saved_vi = _vi.get_version_info
        try:
            mod.web = _web_stub
            _vi.get_version_info = lambda: types.SimpleNamespace(base_version=fx.get("version") or "")
            _aio.run(R._handle_health(types.SimpleNamespace(headers={})))
            p = seen["payload"]
            return "%s|%s|%s" % (p["status"], p["platform"], p["version"])
        finally:
            mod.web = saved_web
            _vi.get_version_info = saved_vi

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
