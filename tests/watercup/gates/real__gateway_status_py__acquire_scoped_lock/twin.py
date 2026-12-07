"""twin for gateway/status.py:acquire_scoped_lock."""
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
    PY_FN = "acquire_scoped_lock"
    C_FN = "acquire_scoped_lock"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile
        td = Path(tempfile.mkdtemp())
        saved_path = mod._get_scope_lock_path
        saved_at = mod._acquire_scoped_lock_at
        saved_rec = mod.unusable_lock_dir_recovered
        try:
            mod._get_scope_lock_path = lambda scope, identity: td / "x.lock"
            def _fake_at(lock_path, scope, identity, metadata):
                if fx.get("raise_perm"):
                    raise PermissionError("denied")
                return (bool(fx.get("acquired")), fx.get("holder"))
            mod._acquire_scoped_lock_at = _fake_at
            mod.unusable_lock_dir_recovered = lambda parent: None
            try:
                r = self._fn(fx.get("scope") or "discord", fx.get("identity") or "id1")
                return "%s|%s" % (r[0], r[1] or "none")
            except Exception as e:
                return "raise:%s" % type(e).__name__
        finally:
            mod._get_scope_lock_path = saved_path
            mod._acquire_scoped_lock_at = saved_at
            mod.unusable_lock_dir_recovered = saved_rec

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
