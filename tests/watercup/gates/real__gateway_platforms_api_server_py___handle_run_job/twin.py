"""twin for gateway/platforms/api_server.py:_handle_run_job."""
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
    PY_FN = "_handle_run_job"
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
        R._cron_request_guard = lambda req, need_job_id=False, check_draining=False: (fx.get("job_id"), "GUARDERR" if fx.get("guard_err") else None)
        R._job_response = lambda fn, job_id, notify=False: (fn(job_id), "RESP")[1]
        seen = {}
        def _jr(payload, **kw):
            seen.update(payload=payload, status=kw.get("status", 200))
            return "RESP"
        _trig = []
        saved = (mod.web, mod._cron_trigger, mod._error_response)
        try:
            mod.web = types.SimpleNamespace(json_response=_jr)
            mod._cron_trigger = lambda job_id, **kw: _trig.append(job_id) or {"id": job_id}
            mod._error_response = lambda msg, status, **kw: "ERRRESP"
            class _Req:
                async def json(self):
                    return dict(fx.get("body") or {})
            r = _aio.run(R._handle_run_job(_Req()))
            if r == "GUARDERR":
                return "GUARDERR"
            if _trig:
                return "triggered"
            return "SCANERR"
        finally:
            (mod.web, mod._cron_trigger, mod._error_response) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
