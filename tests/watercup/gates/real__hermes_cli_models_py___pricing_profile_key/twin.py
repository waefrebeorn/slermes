"""twin for hermes_cli/models.py:_pricing_profile_key."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "_pricing_profile_key"
    C_FN = "_pricing_profile_key"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_constants")
        stub.hermes_home_key = lambda: fx.get("key") or "homekey"
        saved_const = sys.modules.get("hermes_constants")
        try:
            sys.modules["hermes_constants"] = stub
            return str(self._fn())
        finally:
            if saved_const is None:
                sys.modules.pop("hermes_constants", None)
            else:
                sys.modules["hermes_constants"] = saved_const

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
