"""twin for gateway/platforms/api_server.py:_cron_origin_from_request."""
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
    PY_FN = "_cron_origin_from_request"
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
        R._request_audit_context = lambda req: dict(fx.get("ctx") or {})
        r = R._cron_origin_from_request(types.SimpleNamespace())
        order = ("platform", "chat_id", "source_ip", "peer_ip", "forwarded_for", "real_ip", "user_agent", "peer_principal")
        return ",".join("%s=%s" % (k, r[k]) for k in order if k in r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
