"""twin for agent/auxiliary_client.py:_pool_cache_hint."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_pool_cache_hint"
    C_FN = "*auxc_pool_cache_hint_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_load = mod._load_pool_with_credentials
        saved_peek = mod._peek_pool_entry
        saved_digest = mod._pool_credential_digest
        saved_main = mod._read_main_provider
        class _Pool:
            pass
        def _entry():
            e = fx.get("entry")
            return types.SimpleNamespace(**e) if isinstance(e, dict) else None
        try:
            mod._load_pool_with_credentials = lambda provider, _sfx="": (_Pool() if fx.get("pool") else None)
            mod._peek_pool_entry = lambda provider, pool=None, model=None: _entry()
            mod._pool_credential_digest = lambda pool, entry=None: ("D" if fx.get("digest_present") else "")
            mod._read_main_provider = lambda: fx.get("main_provider") or ""
            r = self._fn(fx.get("p") or "", main_runtime=fx.get("runtime"))
            return r
        finally:
            mod._load_pool_with_credentials = saved_load
            mod._peek_pool_entry = saved_peek
            mod._pool_credential_digest = saved_digest
            mod._read_main_provider = saved_main

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
