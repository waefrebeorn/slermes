"""twin for gateway/platforms/api_server.py:_run_idempotency_scope."""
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
    PY_FN = "_run_idempotency_scope"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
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
        saved = _runs._run_idempotency_scope
        try:
            _runs._run_idempotency_scope = lambda adapter, request, _api_server=None: fx.get("scope")
            return R._run_idempotency_scope(types.SimpleNamespace())
        finally:
            _runs._run_idempotency_scope = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
