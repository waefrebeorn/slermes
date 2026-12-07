"""twin for gateway/platforms/api_server.py:_check_run_auth."""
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
    PY_FN = "_check_run_auth"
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
        def _delegate(adapter, request, permission=None, _api_server=None):
            seen.update(permission=permission, run_id=getattr(request, "run_id", None))
            return "RUNRESP"
        saved = _runs._check_run_auth
        try:
            _runs._check_run_auth = _delegate
            req = types.SimpleNamespace(run_id=fx.get("run_id"))
            _aio_result = R._check_run_auth(req, permission=fx.get("permission"))
            return "delegate|%s|%s" % (seen.get("permission") or "", seen.get("run_id") or "")
        finally:
            _runs._check_run_auth = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
