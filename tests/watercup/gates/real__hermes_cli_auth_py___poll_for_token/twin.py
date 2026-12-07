"""twin for hermes_cli/auth.py:_poll_for_token."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth.py"
    PY_FN = "_poll_for_token"
    C_FN = "_poll_for_token"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = None
        for _n in (n for n in sys.modules if "auth_device_flow" in n):
            mod = sys.modules[_n]
            break
        if mod is None:
            import hermes_cli.auth_device_flow as mod
        class _Resp:
            status_code = 200
            headers = {}
            def json(self):
                return {"access_token": "AT"}
        class _Client:
            def post(self, url, data=None, **kw):
                return _Resp()
        r = mod._poll_for_token(_Client(), "https://p.example", "cid", "devcode", 5, 1)
        return str((r or {}).get("access_token")) if isinstance(r, dict) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
