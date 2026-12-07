"""twin for gateway/platforms/api_server.py:_draining_response."""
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
    PY_FN = "_draining_response"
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
        R._gateway_is_draining = lambda: bool(fx.get("draining"))
        seen = {}
        def _err(msg, status, code=None, headers=None, **kw):
            seen.update(msg=msg, status=status, code=code, headers=headers)
            return "ERRRESP"
        saved = mod._error_response
        try:
            mod._error_response = _err
            r = R._draining_response()
            if r is None:
                return "none"
            return "%s|%d|%s|Retry-After=%s" % (seen.get("msg"), seen.get("status"), seen.get("code"), (seen.get("headers") or {}).get("Retry-After"))
        finally:
            mod._error_response = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
