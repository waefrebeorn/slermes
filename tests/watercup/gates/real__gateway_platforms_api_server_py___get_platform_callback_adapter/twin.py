"""twin for gateway/platforms/api_server.py:_get_platform_callback_adapter."""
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
    PY_FN = "_get_platform_callback_adapter"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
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
        R.gateway_runner = None
        app = {}
        if fx.get("injected") is not None:
            app["platform_event_adapters"] = {fx.get("platform_name"): fx.get("injected")}
        if fx.get("direct") is not None:
            app["%s_adapter" % fx.get("platform_name")] = fx.get("direct")
        if fx.get("runner_adapter") is not None:
            app["gateway_runner"] = types.SimpleNamespace(platform_adapters={fx.get("platform_name"): fx.get("runner_adapter")})
        req = types.SimpleNamespace(app=app)
        r = R._get_platform_callback_adapter(req, fx.get("platform_name") or "")
        return r if isinstance(r, str) else ("none" if r is None else "adapter")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
