"""twin for gateway/platforms/api_server.py:_runtime_request_from_persisted_session_lock."""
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
    PY_FN = "_runtime_request_from_persisted_session_lock"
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
        R._parse_session_model_config = lambda mc: ({"browser_model_lock": fx.get("lock_config")} if fx.get("lock_config") is not None else {})
        R._resolve_route = lambda alias: ({"model": fx.get("resolved_model")} if fx.get("resolved_model") else None)
        r = R._runtime_request_from_persisted_session_lock(fx.get("session"), fx.get("body") or {})
        if r is None:
            return "none"
        req = r.get("requested") or {}
        route = r.get("route") or {}
        return "%s|%s|%s|%s" % (req.get("model") or "", req.get("provider") or "", route.get("model") or "none", r.get("route_source") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
