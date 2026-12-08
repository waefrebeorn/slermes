"""twin for hermes_cli/nous_account.py:is_free_tier."""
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
    PY_FN = "is_free_tier"
    C_FN = "is_free_tier"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("NousPortalAccountInfo")
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        object.__setattr__(obj, "logged_in", True)
        object.__setattr__(obj, "source", "jwt")
        object.__setattr__(obj, "fresh", False)
        object.__setattr__(obj, "paid_service_access", False)
        return str(obj.is_free_tier)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
