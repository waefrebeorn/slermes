"""twin for gateway/platforms/api_server.py:_activate_admitted_request."""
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
    PY_FN = "_activate_admitted_request"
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
        seen = []
        saved = mod._release_pending_api_work
        tok = mod._api_agent_request_reservation.set(fx.get("reservation") if fx.get("reservation_present") else None)
        try:
            mod._release_pending_api_work = lambda adapter, reservation: seen.append(reservation.get("id") if isinstance(reservation, dict) else reservation)
            R._activate_admitted_request()
            return "released:" + str(seen[0]) if seen else "none"
        finally:
            mod._release_pending_api_work = saved
            mod._api_agent_request_reservation.reset(tok)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
