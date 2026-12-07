"""twin for gateway/platforms/api_server.py:_request_owns_run."""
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
    PY_FN = "_request_owns_run"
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
        seen = {}
        def _owns(adapter, request, run_id):
            seen["run_id"] = run_id
            return bool(fx.get("owns"))
        saved = _runs._request_owns_run
        try:
            _runs._request_owns_run = _owns
            r = R._request_owns_run(types.SimpleNamespace(), fx.get("run_id") or "")
            return "%d|%s" % (1 if r else 0, seen.get("run_id") or "")
        finally:
            _runs._request_owns_run = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
