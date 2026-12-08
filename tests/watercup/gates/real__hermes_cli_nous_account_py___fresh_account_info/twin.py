"""twin for hermes_cli/nous_account.py:_fresh_account_info."""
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
    PY_FN = "_fresh_account_info"
    C_FN = "_fresh_account_info"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        for _k in [k for k in os.environ if "NOUS" in k.upper()]:
            del os.environ[_k]
        auth = importlib.import_module("hermes_cli.auth")
        auth.resolve_nous_access_token = lambda: "tok"
        auth.get_provider_auth_state = lambda _p: {"portal_base_url": "https://p.example"}
        self._mod._fetch_nous_account_info = lambda _t, _u=None: {"user": {"email": "a@b.c"}}
        r = self._fn({}, True, None)
        return "%s:%s:%s" % (r.source, r.email, r.portal_base_url)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
