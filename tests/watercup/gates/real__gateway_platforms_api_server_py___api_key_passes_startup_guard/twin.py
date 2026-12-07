"""twin for gateway/platforms/api_server.py:_api_key_passes_startup_guard."""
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
    PY_FN = "_api_key_passes_startup_guard"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import hermes_cli.auth as _auth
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
        R._api_key = fx.get("api_key") or ""
        R._host = fx.get("host") or "127.0.0.1"
        saved = _auth.has_usable_secret
        try:
            _auth.has_usable_secret = lambda key, min_length=0: bool(fx.get("usable"))
            return "1" if R._api_key_passes_startup_guard() else "0"
        finally:
            _auth.has_usable_secret = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
