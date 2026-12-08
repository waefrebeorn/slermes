"""twin for hermes_cli/nous_account.py:_info_from_valid_jwt."""
import base64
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
    PY_FN = "_info_from_valid_jwt"
    C_FN = "_info_from_valid_jwt"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        def _b64(d):
            return base64.urlsafe_b64encode(json.dumps(d, separators=(",", ":")).encode()).rstrip(b"=").decode()
        claims = {"sub": "u1", "exp": 4102444800, "paid_access": True, "org_id": "o1"}
        token = _b64({"alg": "none", "typ": "JWT"}) + "." + _b64(claims) + ".x"
        try:
            r = self._fn(token, {}, "https://p.example", 60)
            return "None" if r is None else "%s:%s:%s:%s" % (r.user_id, r.source, r.paid_service_access, r.org_id)
        except BaseException as exc:
            return "exc:%s:%s" % (type(exc).__name__, str(exc)[:40])


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
