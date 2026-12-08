"""twin for hermes_cli/nous_account.py:get_nous_portal_account_info."""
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
    PY_FN = "get_nous_portal_account_info"
    C_FN = "get_nous_portal_account_info"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        for _k in [k for k in os.environ if "NOUS" in k.upper()]:
            del os.environ[_k]
        auth = importlib.import_module("hermes_cli.auth")
        auth.get_provider_auth_state = lambda _p: {}
        anon = importlib.import_module("hermes_cli.anon_auth")
        anon.guest_without_free_tier = lambda _s: True
        self._mod._info_from_oauth_pool = lambda *a, **k: None
        self._mod._info_from_inference_key_pool = lambda *a, **k: None
        r = self._fn()
        return "%s:%s:%s" % (r.logged_in, r.source, r.portal_base_url)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
