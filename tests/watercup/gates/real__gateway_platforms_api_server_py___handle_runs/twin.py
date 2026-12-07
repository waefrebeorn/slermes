"""twin for gateway/platforms/api_server.py:_handle_runs."""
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
    PY_FN = "_handle_runs"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        mod = self._mod
        import gateway.platforms.api_server_runs as _runs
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
        R._check_auth = lambda req: None
        R._pending_agent_requests = 0
        seen = {}
        async def _runs_fn(adapter, request, _api_server=None):
            seen["called"] = True
            return "RUNSRESP"
        saved = _runs._handle_runs
        try:
            _runs._handle_runs = _runs_fn
            r = _aio.run(R._handle_runs(types.SimpleNamespace(headers={}, method="GET", path="/v1/runs", path_qs="/v1/runs", remote="127.0.0.1", transport=None)))
            return "delegate|%s" % ("RUNS" if seen.get("called") else "none")
        finally:
            _runs._handle_runs = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
