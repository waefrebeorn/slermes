"""twin for agent/credential_pool.py:_write_through_provider_state_to_global_root."""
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
    PY_FN = "_write_through_provider_state_to_global_root"
    C_FN = "_write_through_provider_state_to_global_root"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        root_file = td / "auth.json"
        root_file.write_text(json.dumps(fx.get("root_store") or {}))
        auth_mod = mod.auth_mod
        saved_g = auth_mod._global_auth_file_path
        saved_guard = getattr(mod, "_guarded_global_root", None)
        try:
            auth_mod._global_auth_file_path = lambda: root_file
            if saved_guard is not None:
                mod._guarded_global_root = lambda p: p
            self._fn(fx.get("provider_id") or "nous", fx.get("state") or {})
            data = json.loads(root_file.read_text())
            return str((data.get("providers") or {}).get(fx.get("provider_id") or "nous", {}).get("access_token"))
        finally:
            auth_mod._global_auth_file_path = saved_g
            if saved_guard is not None:
                mod._guarded_global_root = saved_guard

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
