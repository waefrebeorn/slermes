"""twin for gateway/status.py:scoped_lock_owner_label."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/status.py"
    PY_FN = "scoped_lock_owner_label"
    C_FN = "scoped_lock_owner_label"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import re as _re
        const_stub = types.ModuleType("hermes_constants")
        const_stub.PROFILE_ID_RE = _re.compile(r"^[a-z0-9][a-z0-9_-]*$")
        saved_c = sys.modules.get("hermes_constants")
        saved_label = mod._profile_label_for_home
        try:
            sys.modules["hermes_constants"] = const_stub
            mod._profile_label_for_home = lambda home: fx.get("home_label")
            r = self._fn(fx.get("record"))
            return r if r else "none"
        finally:
            if saved_c is None:
                sys.modules.pop("hermes_constants", None)
            else:
                sys.modules["hermes_constants"] = saved_c
            mod._profile_label_for_home = saved_label

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
