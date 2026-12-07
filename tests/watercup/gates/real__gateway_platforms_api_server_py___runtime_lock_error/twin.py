"""twin for gateway/platforms/api_server.py:_runtime_lock_error."""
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
    PY_FN = "_runtime_lock_error"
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
        seen = {}
        def _err(msg, status, code=None, **kw):
            seen.update(msg=msg, status=status, code=code)
            return "ERRRESP"
        saved = mod._error_response
        try:
            mod._error_response = _err
            rr = {"require_model_lock": bool(fx.get("require_lock")), "requested": {"model": fx.get("model"), "provider": fx.get("provider")}, "route": fx.get("route"), "route_source": fx.get("route_source")}
            r = R._runtime_lock_error(rr)
            if r is None:
                return "none"
            return "%s|%d" % (seen.get("msg"), seen.get("status"))
        finally:
            mod._error_response = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
