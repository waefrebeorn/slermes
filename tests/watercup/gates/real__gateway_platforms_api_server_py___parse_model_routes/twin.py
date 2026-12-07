"""twin for gateway/platforms/api_server.py:_parse_model_routes."""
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
    PY_FN = "_parse_model_routes"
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
        r = R._parse_model_routes(fx.get("raw"))
        parts = []
        for alias, route in r.items():
            parts.append("%s=%s" % (alias, ",".join("%s=%s" % (k, route[k]) for k in ("model", "provider", "api_key", "base_url") if k in route)))
        return ";".join(parts)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
