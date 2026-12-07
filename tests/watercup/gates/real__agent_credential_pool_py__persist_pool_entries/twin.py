"""twin for agent/credential_pool.py:persist_pool_entries."""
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
    PY_FN = "persist_pool_entries"
    C_FN = "persist_pool_entries"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_borrow = mod._borrowed_single_use_pool_root
        saved_owns = getattr(mod, "_profile_owns_pool_provider", None)
        auth_mod = mod.auth_mod
        saved_save = getattr(auth_mod, "_save_credential_pool", None)
        saved_write = getattr(mod, "write_credential_pool", None)
        saved_load = getattr(mod, "_load_auth_store", None)
        calls = []
        try:
            mod._borrowed_single_use_pool_root = lambda: None
            if saved_owns is not None:
                mod._profile_owns_pool_provider = lambda provider: True
            if saved_write is not None:
                mod.write_credential_pool = lambda provider, rows, **kw: calls.append((provider, len(rows))) or rows
            r = self._fn(fx.get("provider") or "testprov", fx.get("payloads") or [])
            return "%s|%s" % (calls[0][0] if calls else "none", calls[0][1] if calls else "-")
        finally:
            mod._borrowed_single_use_pool_root = saved_borrow
            if saved_owns is not None:
                mod._profile_owns_pool_provider = saved_owns
            if saved_write is not None:
                mod.write_credential_pool = saved_write

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
