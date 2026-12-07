"""twin for gateway/platforms/api_server.py:_concurrency_limited_response."""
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
    PY_FN = "_concurrency_limited_response"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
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
        R._max_concurrent_runs = int(fx.get("limit") or 0)
        R.active_agent_work_count = lambda: int(fx.get("inflight") or 0)
        seen = {}
        def _err(msg, status, code=None, headers=None, **kw):
            seen.update(msg=msg, status=status, code=code, headers=headers)
            return "ERRRESP"
        saved = mod._error_response
        tok = mod._api_agent_request_reservation.set({"active": bool(fx.get("reservation_active"))} if fx.get("reservation_present") else None)
        try:
            mod._error_response = _err
            r = R._concurrency_limited_response()
            if r is None:
                return "none"
            return "%s|%d|%s|Retry-After=%s" % (seen.get("msg"), seen.get("status"), seen.get("code"), (seen.get("headers") or {}).get("Retry-After"))
        finally:
            mod._error_response = saved
            mod._api_agent_request_reservation.reset(tok)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
