"""twin for gateway/platforms/api_server.py:_request_route_conflict_error."""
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
    PY_FN = "_request_route_conflict_error"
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
        R._session_model_override_for = lambda key: ({"model": "x"} if fx.get("has_override") else None)
        r = R._request_route_conflict_error(session_id=fx.get("session_id"), gateway_session_key=fx.get("gateway_session_key"), requested_model=fx.get("requested_model"), requested_provider=fx.get("requested_provider"), route=fx.get("route"))
        return r if r else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
