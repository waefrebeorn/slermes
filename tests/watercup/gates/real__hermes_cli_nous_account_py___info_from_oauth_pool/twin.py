"""twin for hermes_cli/nous_account.py:_info_from_oauth_pool."""
import base64
import importlib
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/nous_account.py"
    PY_FN = "_info_from_oauth_pool"
    C_FN = "_info_from_oauth_pool"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        def _b64(d):
            return base64.urlsafe_b64encode(json.dumps(d, separators=(",", ":")).encode()).rstrip(b"=").decode()
        claims = {"sub": "u9", "exp": 4102444800, "paid_access": False, "org_id": "o9"}
        token = _b64({"alg": "none", "typ": "JWT"}) + "." + _b64(claims) + ".x"
        entry = types.SimpleNamespace(access_token=token, auth_type="oauth", refresh_token=None, portal_base_url=None, client_id="c1", inference_base_url="https://i.example", agent_key=None, label="lab")
        self._mod._select_nous_pool_entry = lambda: entry
        r = self._fn(False, 60, "https://p.example")
        return "None" if r is None else "%s:%s:%s" % (r.source, r.user_id, r.credential_source)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
