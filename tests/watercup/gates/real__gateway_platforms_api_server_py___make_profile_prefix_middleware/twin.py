"""twin for gateway/platforms/api_server.py:_make_profile_prefix_middleware."""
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
    PY_FN = "_make_profile_prefix_middleware"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        import contextlib as _cl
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
        R._resolve_request_profile = lambda req: (mod._PROFILE_REJECTED if fx.get("rejected") else fx.get("profile"))
        R._profile_scope = lambda profile: _cl.nullcontext()
        import gateway.platforms.api_server_profile_prefix as _pfx
        saved_rej = _pfx.rejection_response
        _web_stub = types.SimpleNamespace(middleware=lambda fn: fn)
        saved_web = mod.web
        seen = {}
        try:
            mod.web = _web_stub
            _pfx.rejection_response = lambda req: "REJECTED"
            mw = R._make_profile_prefix_middleware()
            async def _handler(req):
                seen["profile"] = mod._api_request_profile.get()
                return "HANDLED"
            r = _aio.run(mw(types.SimpleNamespace(), _handler))
            if r == "REJECTED":
                return "REJECTED"
            return "ran|%s" % (seen.get("profile") or "none")
        finally:
            mod.web = saved_web
            _pfx.rejection_response = saved_rej

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
