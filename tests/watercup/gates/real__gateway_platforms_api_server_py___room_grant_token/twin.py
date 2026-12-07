"""twin for gateway/platforms/api_server.py:_room_grant_token."""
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
    PY_FN = "_room_grant_token"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import gateway.platforms.api_server_room_grants as _grants
        saved = _grants._room_grant_token
        try:
            _grants._room_grant_token = lambda request: fx.get("token")
            return mod.APIServerAdapter._room_grant_token(types.SimpleNamespace())
        finally:
            _grants._room_grant_token = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
