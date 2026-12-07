"""twin for hermes_cli/auth.py:mark_provider_active_if_unset."""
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
    PY_FN = "mark_provider_active_if_unset"
    C_FN = "mark_provider_active_if_unset"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import contextlib as _cl
        @_cl.contextmanager
        def _fake_lock(*a, **kw):
            yield
        saved = []
        saved_al = getattr(mod, "_auth_store_lock", None)
        saved_load = getattr(mod, "_load_auth_store", None)
        saved_save = getattr(mod, "_save_auth_store", None)
        try:
            if saved_al is not None:
                mod._auth_store_lock = _fake_lock
            if saved_load is not None:
                mod._load_auth_store = lambda: {}
            if saved_save is not None:
                mod._save_auth_store = lambda s: saved.append(dict(s))
            self._fn(fx.get("provider_id") or "nous")
            return str(saved[0].get("active_provider")) if saved else "unsaved"
        finally:
            if saved_al is not None:
                mod._auth_store_lock = saved_al
            if saved_load is not None:
                mod._load_auth_store = saved_load
            if saved_save is not None:
                mod._save_auth_store = saved_save

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
