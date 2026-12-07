"""twin for hermes_cli/auth.py:get_external_process_provider_status."""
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
    PY_FN = "get_external_process_provider_status"
    C_FN = "get_external_process_provider_status"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_load = getattr(mod, "_load_auth_store", None)
        try:
            if saved_load is not None:
                mod._load_auth_store = lambda: {"providers": {}}
            r = self._fn(fx.get("provider_id") or "external")
            if isinstance(r, dict):
                return "keys:many" if len(r) >= 10 else "keys:few"
            return str(r)
        finally:
            if saved_load is not None:
                mod._load_auth_store = saved_load

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
