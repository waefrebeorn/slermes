"""twin for gateway/platforms/api_server.py:_cors_headers_for_origin."""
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
    PY_FN = "_cors_headers_for_origin"
    C_FN = "gw_apis_cors_core"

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
        R._cors_origins = list(fx.get("origins") or [])
        r = R._cors_headers_for_origin(fx.get("origin") or "")
        if r is None:
            return "none"
        return ";".join("%s=%s" % (k, r[k]) for k in sorted(r))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
