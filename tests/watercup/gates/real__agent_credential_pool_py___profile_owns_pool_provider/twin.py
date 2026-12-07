"""twin for agent/credential_pool.py:_profile_owns_pool_provider."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/credential_pool.py"
    PY_FN = "_profile_owns_pool_provider"
    C_FN = "_profile_owns_pool_provider"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        auth_mod = getattr(mod, "auth_mod", None) or getattr(mod, "auth", None)
        saved_fn = getattr(auth_mod, "_global_auth_file_path", None) if auth_mod is not None else None
        try:
            if auth_mod is not None and saved_fn is not None:
                auth_mod._global_auth_file_path = lambda: None
            return str(self._fn(fx.get("provider") or "anthropic"))
        finally:
            if auth_mod is not None and saved_fn is not None:
                auth_mod._global_auth_file_path = saved_fn

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
