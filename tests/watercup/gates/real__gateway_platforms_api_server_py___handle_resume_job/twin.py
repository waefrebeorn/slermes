"""twin for gateway/platforms/api_server.py:_handle_resume_job."""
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
    PY_FN = "_handle_resume_job"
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
        seen = {}
        async def _lookup(request, fn, notify=None):
            seen.update(fn_name=getattr(fn, "__name__", str(fn)), notify=notify)
            return "LOOKUPRESP"
        R._job_lookup_or_mutate = _lookup
        _aio.run(R._handle_resume_job(types.SimpleNamespace()))
        return "lookup|%s|%s" % (seen.get("fn_name"), 1 if seen.get("notify") else 0)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
