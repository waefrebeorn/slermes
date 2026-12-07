"""twin for gateway/status.py:_profile_label_for_home."""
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
    PY_FN = "_profile_label_for_home"
    C_FN = "_profile_label_for_home"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import re as _re
        const_stub = types.ModuleType("hermes_constants")
        const_stub.PROFILE_ID_RE = _re.compile(r"^[a-z0-9][a-z0-9_-]*$")
        const_stub.get_default_hermes_root = lambda: Path("/home/u/.hermes")
        saved_c = sys.modules.get("hermes_constants")
        saved_def = getattr(mod, "_get_platform_default_hermes_home", None)
        try:
            sys.modules["hermes_constants"] = const_stub
            def _def_home():
                return Path("/home/u/.hermes")
            mod._get_platform_default_hermes_home = _def_home
            r = self._fn(fx.get("path") or "")
            return r if r else "none"
        finally:
            if saved_c is None:
                sys.modules.pop("hermes_constants", None)
            else:
                sys.modules["hermes_constants"] = saved_c
            if saved_def is not None:
                mod._get_platform_default_hermes_home = saved_def

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
