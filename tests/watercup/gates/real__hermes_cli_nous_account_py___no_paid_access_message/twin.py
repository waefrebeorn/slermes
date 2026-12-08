"""twin for hermes_cli/nous_account.py:_no_paid_access_message."""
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
    PY_FN = "_no_paid_access_message"
    C_FN = "_no_paid_access_message"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("NousPortalAccountInfo")
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        object.__setattr__(obj, "account_tier", None)
        object.__setattr__(obj, "paid_service_access_info", None)
        return str(self._fn(obj, "x", "https://b.example"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
