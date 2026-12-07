"""twin for gateway/platforms/api_server.py:_handle_list_jobs."""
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
    PY_FN = "_handle_list_jobs"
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
        R._cron_request_guard = lambda req, need_job_id=False: (None, "GUARDERR" if fx.get("guard_err") else None)
        R._cron_error_response = lambda exc: "CRONERR"
        saved_list = mod._cron_list
        seen = {}
        def _jr(payload, **kw):
            seen["payload"] = payload
            return "RESP"
        _web_stub = types.SimpleNamespace(json_response=_jr)
        saved_web = mod.web
        try:
            mod.web = _web_stub
            mod._cron_list = lambda include_disabled=False: list(fx.get("jobs") or [])
            req = types.SimpleNamespace(query={"include_disabled": fx.get("include_disabled") or ""}, headers={})
            r = _aio.run(R._handle_list_jobs(req))
            if r == "GUARDERR":
                return "GUARDERR"
            jobs = seen["payload"]["jobs"]
            return ",".join(str(j.get("id") if isinstance(j, dict) else j) for j in jobs)
        finally:
            mod.web = saved_web
            mod._cron_list = saved_list

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
