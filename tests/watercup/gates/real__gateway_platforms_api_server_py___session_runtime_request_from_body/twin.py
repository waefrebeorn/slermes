"""twin for gateway/platforms/api_server.py:_session_runtime_request_from_body."""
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
    PY_FN = "_session_runtime_request_from_body"
    C_FN = "gw_apis_clean_runtime_core"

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
        R._model_name = fx.get("my_model")
        route = fx.get("route")
        def _resolve(alias):
            return route
        R._resolve_route = _resolve
        r = R._session_runtime_request_from_body(fx.get("body") or {})
        req = r.get("requested") or {}
        rt = r.get("route") or {}
        return "%s|%s|%s|%s|%s|%s" % (req.get("provider") or "", req.get("model") or "none", req.get("raw_model") or "", r.get("route_source") or "", rt.get("model") or "none", rt.get("provider") or "none")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
