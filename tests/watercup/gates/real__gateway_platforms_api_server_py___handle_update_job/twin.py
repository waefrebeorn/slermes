"""twin for gateway/platforms/api_server.py:_handle_update_job."""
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
    PY_FN = "_handle_update_job"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        mod = self._mod
        _cj = types.ModuleType("gateway.platforms.api_server_cron_jobs")
        _cj.handle_update_job = _upd_placeholder if False else None
        _saved_cj = sys.modules.get("gateway.platforms.api_server_cron_jobs")
        sys.modules["gateway.platforms.api_server_cron_jobs"] = _cj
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
        async def _upd(adapter, request):
            seen["called"] = True
            return "UPDRESP"
        saved = _cj.handle_update_job
        try:
            _cj.handle_update_job = _upd
            r = _aio.run(R._handle_update_job(types.SimpleNamespace()))
            return "delegate|%s" % ("UPD" if seen.get("called") else "none")
        finally:
            _cj.handle_update_job = saved
            if _saved_cj is None:
                sys.modules.pop("gateway.platforms.api_server_cron_jobs", None)
            else:
                sys.modules["gateway.platforms.api_server_cron_jobs"] = _saved_cj

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
