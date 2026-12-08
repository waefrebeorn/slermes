"""twin for hermes_cli/nous_account.py:_info_from_account_payload."""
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
    PY_FN = "_info_from_account_payload"
    C_FN = "_info_from_account_payload"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        payload = fx.get("payload") or {}
        r = self._fn(payload, state={}, portal_base_url=None)
        return "%s:%s:%s:%s" % (r.email, r.org_slug, r.paid_service_access, r.source)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
