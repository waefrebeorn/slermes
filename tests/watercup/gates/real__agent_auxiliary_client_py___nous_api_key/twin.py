"""twin for agent/auxiliary_client.py:_nous_api_key."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_nous_api_key"
    C_FN = "*auxc_nous_api_key_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import hermes_cli.auth as _auth
        saved = _auth._nous_invoke_jwt_is_usable
        def _usable(token, scope=None, expires_at=None, obtained_at=None):
            if token == (fx.get("provider") or {}).get("agent_key"):
                return bool(fx.get("agent_usable"))
            return bool(fx.get("access_usable"))
        try:
            _auth._nous_invoke_jwt_is_usable = _usable
            return self._fn(fx.get("provider") or {})
        finally:
            _auth._nous_invoke_jwt_is_usable = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
