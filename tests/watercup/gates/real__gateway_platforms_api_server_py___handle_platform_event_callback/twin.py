"""twin for gateway/platforms/api_server.py:_handle_platform_event_callback."""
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
    PY_FN = "_handle_platform_event_callback"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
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
        R._api_key = "K"
        seen = {}
        if fx.get("adapter_none"):
            R._get_platform_callback_adapter = lambda req, name: None
        else:
            class _Adapter:
                pass
            ad = _Adapter()
            if not fx.get("unsupported"):
                async def _verify(auth_header):
                    return (bool(fx.get("verify_ok")), fx.get("verify_code") or "bad_sig")
                async def _dispatch(request):
                    seen["dispatched"] = True
                    return "DISPATCHED"
                ad.verify_http_event_request = _verify
                ad.dispatch_http_event = _dispatch
            R._get_platform_callback_adapter = lambda req, name: ad
        saved_err = mod._error_response
        try:
            mod._error_response = lambda msg, status, code=None, **kw: "ERR%d:%s" % (status, code)
            req = types.SimpleNamespace(match_info={"platform": fx.get("platform") or ""}, headers={"Authorization": "Bearer x"})
            r = _aio.run(R._handle_platform_event_callback(req))
            if isinstance(r, str) and r.startswith("ERR"):
                return r
            if seen.get("dispatched"):
                return "dispatched"
            return "other:%s" % (r,)
        finally:
            mod._error_response = saved_err

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
