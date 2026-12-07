"""twin for gateway/platforms/api_server.py:_effective_session_runtime_request."""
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
    PY_FN = "_effective_session_runtime_request"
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
        R._session_runtime_request_from_body = lambda body: dict(fx.get("runtime") or {})
        R._runtime_request_from_persisted_session_lock = lambda session, body: fx.get("persisted")
        r = R._effective_session_runtime_request(session=fx.get("session"), body=fx.get("body") or {})
        return r.get("tag") or "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
