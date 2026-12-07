"""twin for gateway/platforms/api_server.py:_admit_api_agent_request."""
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
    PY_FN = "_admit_api_agent_request"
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
        from gateway.config import Platform as _Platform
        R.platform = _Platform.LOCAL
        R._pending_agent_requests = int(fx.get("initial") or 0)
        R._check_auth = lambda req: (None if fx.get("auth_ok") else "AUTHERR")
        R._draining_response = lambda: ("DRAIN" if fx.get("draining") else None)
        calls = []
        async def _handler(self, request):
            calls.append(self._pending_agent_requests)
            return "HANDLED"
        import gateway.platforms.api_server_runs as _runs
        _saved_uses = _runs._uses_room_run_auth
        _runs._uses_room_run_auth = lambda adapter, request: False
        try:
            wrapped = mod._admit_api_agent_request(_handler)
            r = _aio.run(wrapped(R, types.SimpleNamespace()))
        finally:
            _runs._uses_room_run_auth = _saved_uses
        return "%s|%d|%d" % (r, calls[0] if calls else -1, R._pending_agent_requests)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
