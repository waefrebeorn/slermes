"""twin for gateway/platforms/api_server.py:_resolve_request_profile."""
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
    PY_FN = "_resolve_request_profile"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import gateway.platforms.api_server_profile_prefix as _pfx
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
        seen = {}
        def _resolve(adapter, request):
            seen["adapter"] = adapter
            return fx.get("result")
        saved = _pfx.resolve_request_profile
        try:
            _pfx.resolve_request_profile = _resolve
            r = R._resolve_request_profile(types.SimpleNamespace())
            return (r if r else "none") + "\n"
        finally:
            _pfx.resolve_request_profile = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
