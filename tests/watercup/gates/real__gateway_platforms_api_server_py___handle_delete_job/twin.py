"""twin for gateway/platforms/api_server.py:_handle_delete_job."""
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
    PY_FN = "_handle_delete_job"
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
        R._cron_request_guard = lambda req, need_job_id=False, **kw: (fx.get("job_id"), "GUARDERR" if fx.get("guard_err") else None)
        R._cron_error_response = lambda exc: "CRONERR"
        notified = []
        saved = (mod.web, mod._cron_remove, mod._notify_cron_provider_jobs_changed)
        seen = {}
        def _jr(payload, **kw):
            seen.update(payload=payload, status=kw.get("status", 200))
            return "RESP"
        try:
            mod.web = types.SimpleNamespace(json_response=_jr)
            mod._cron_remove = lambda job_id: bool(fx.get("removed"))
            mod._notify_cron_provider_jobs_changed = lambda: notified.append(1)
            r = _aio.run(R._handle_delete_job(types.SimpleNamespace()))
            if r == "GUARDERR":
                return "GUARDERR"
            if seen.get("status") == 404:
                return "404"
            return "ok|%s" % ("notified" if notified else "silent")
        finally:
            (mod.web, mod._cron_remove, mod._notify_cron_provider_jobs_changed) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
