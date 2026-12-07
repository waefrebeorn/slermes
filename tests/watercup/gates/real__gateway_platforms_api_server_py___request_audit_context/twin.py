"""twin for gateway/platforms/api_server.py:_request_audit_context."""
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
    PY_FN = "_request_audit_context"
    C_FN = "gw_apis_clean_log_core"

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
        transport = types.SimpleNamespace(get_extra_info=lambda name: (fx.get("peer_ip"), 1234) if fx.get("peer_present") else None)
        req = types.SimpleNamespace(remote=fx.get("remote"), transport=(transport if fx.get("peer_present") else None), headers=dict(fx.get("headers") or {}), method=fx.get("method"), path_qs=fx.get("path_qs"))
        r = R._request_audit_context(req)
        return ",".join("%s=%s" % (k, r.get(k) or "") for k in ("remote", "peer_ip", "forwarded_for", "real_ip", "method", "path", "user_agent", "peer_principal"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
