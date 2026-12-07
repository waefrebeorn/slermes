"""twin for gateway/platforms/api_server.py:_room_grant_claims."""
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
    PY_FN = "_room_grant_claims"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import gateway.platforms.api_server_room_grants as _grants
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
        def _claims(adapter, request, permission=None):
            seen["permission"] = permission
            return fx.get("claims") or {}
        saved = _grants._room_grant_claims
        try:
            _grants._room_grant_claims = _claims
            r = R._room_grant_claims(types.SimpleNamespace(), permission=fx.get("permission"))
            return "%s|%s" % (seen.get("permission") or "", ",".join("%s=%s" % (k, r[k]) for k in sorted(r)))
        finally:
            _grants._room_grant_claims = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
