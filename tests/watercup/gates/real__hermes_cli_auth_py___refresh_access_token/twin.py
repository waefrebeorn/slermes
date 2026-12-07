"""twin for hermes_cli/auth.py:_refresh_access_token."""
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
    PY_FN = "_refresh_access_token"
    C_FN = "_refresh_access_token"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import hermes_cli.auth_nous as _an
        class _Resp:
            status_code = 200
            headers = {}
            def json(self):
                return {"access_token": "AT2"}
        class _Client:
            def post(self, url, headers=None, data=None):
                return _Resp()
        r = _an._refresh_access_token(client=_Client(), portal_base_url="https://p.example", client_id="cid", refresh_token="RT1")
        return str(r.get("access_token")) if isinstance(r, dict) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
