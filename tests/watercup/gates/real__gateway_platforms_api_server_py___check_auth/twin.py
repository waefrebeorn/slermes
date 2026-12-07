"""twin for gateway/platforms/api_server.py:_check_auth."""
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
    PY_FN = "_check_auth"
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
        R._expected_api_key = lambda: fx.get("expected_key") or ""
        R._auth_failed_response = lambda: "FAILRESP"
        R._request_audit_log_suffix = lambda req: " audit"
        req = types.SimpleNamespace(headers={"Authorization": fx.get("auth_header") or ""}, remote="127.0.0.1", transport=None)
        tok = mod._api_request_profile.set(fx.get("profile"))
        try:
            r = R._check_auth(req)
            return "ok" if r is None else "fail"
        finally:
            mod._api_request_profile.reset(tok)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
