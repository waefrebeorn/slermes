"""twin for gateway/platforms/api_server.py:_handle_create_job."""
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
    PY_FN = "_handle_create_job"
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
        R._check_auth = lambda req: None
        R._api_key = "K"
        R._MAX_NAME_LENGTH = int(fx.get("max_name") or 0)
        R._cron_request_guard = lambda req, **kw: (None, "GUARDERR" if fx.get("guard_err") else None)
        R._validate_cron_prompt = lambda p: ("PERR" if fx.get("prompt_err") else None)
        R._cron_origin_from_request = lambda req: {"platform": "api_server"}
        seen = {}
        def _jr(payload, **kw):
            seen.update(payload=payload, status=kw.get("status", 200))
            return "RESP"
        _web_stub = types.SimpleNamespace(json_response=_jr)
        created = {}
        def _create(**kw):
            created.update(kw)
            return {"id": fx.get("created_id"), "name": kw.get("name"), "schedule": kw.get("schedule")}
        saved = (mod.web, mod._cron_create)
        class _Req:
            async def json(self):
                return dict(fx.get("body") or {})
        try:
            mod.web = _web_stub
            mod._cron_create = _create
            r = _aio.run(R._handle_create_job(_Req()))
            if r == "GUARDERR":
                return "GUARDERR"
            if r == "PERR":
                return "PERR"
            p = seen["payload"]
            if "error" in p:
                return "%d:%s" % (seen.get("status"), p["error"])
            job = p["job"]
            return "%s|%s|%s" % (job.get("id") or "", job.get("name") or "", job.get("schedule") or "")
        finally:
            (mod.web, mod._cron_create) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
