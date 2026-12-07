"""twin for gateway/platforms/api_server.py:_parse_session_key_header."""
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
    PY_FN = "_parse_session_key_header"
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
        R._api_key = fx.get("api_key") or ""
        seen = {}
        def _err401(msg, status=None, **kw):
            seen["err"] = "E%d" % (status or 0)
            return "ERR"
        def _inv(msg):
            seen["err"] = "invalid:" + msg
            return "ERR"
        saved = (mod._error_response, mod._invalid_request)
        try:
            mod._error_response = _err401
            mod._invalid_request = _inv
            req = types.SimpleNamespace(headers={"X-Hermes-Session-Key": fx.get("header") or ""})
            key, err = R._parse_session_key_header(req)
            return "%s|%s" % (key or "none", seen.get("err") or "none")
        finally:
            (mod._error_response, mod._invalid_request) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
