"""twin for gateway/platforms/api_server.py:_expected_api_key."""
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
    PY_FN = "_expected_api_key"
    C_FN = "gw_apis_expected_key_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import agent.secret_scope as _scope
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
        R._api_key = fx.get("self_key") or ""
        saved = (_scope.get_secret, _auth.has_usable_secret)
        tok = mod._api_request_profile.set(fx.get("profile"))
        try:
            def _get_secret(name, default=""):
                if fx.get("secret_raises"):
                    raise RuntimeError("scope boom")
                return fx.get("secret_val") or ""
            _scope.get_secret = _get_secret
            _auth.has_usable_secret = lambda key, min_length=0: bool(fx.get("usable"))
            return R._expected_api_key()
        finally:
            (_scope.get_secret, _auth.has_usable_secret) = saved
            mod._api_request_profile.reset(tok)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
