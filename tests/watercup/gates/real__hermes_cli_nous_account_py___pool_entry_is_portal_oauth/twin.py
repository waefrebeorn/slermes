"""twin for hermes_cli/nous_account.py:_pool_entry_is_portal_oauth."""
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
    PY_FN = "_pool_entry_is_portal_oauth"
    C_FN = "_pool_entry_is_portal_oauth"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        entry = types.SimpleNamespace(auth_type=fx.get("auth_type") or "", refresh_token=fx.get("refresh_token"))
        return str(self._fn(entry))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
