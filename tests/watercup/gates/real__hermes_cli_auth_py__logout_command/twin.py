"""twin for hermes_cli/auth.py:logout_command."""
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
    PY_FN = "logout_command"
    C_FN = "logout_command"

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
        args = types.SimpleNamespace(provider=fx.get("provider") or "nous")
        try:
            if saved_al is not None:
                mod._auth_store_lock = _fake_lock
            if saved_load is not None:
                mod._load_auth_store = lambda: {"providers": {"nous": {"label": "L1"}}, "active_provider": "nous"}
            if saved_save is not None:
                mod._save_auth_store = lambda s: saved.append(s)
            try:
                self._fn(args)
            except TypeError:
                self._fn(args=args)
            return "cleared" if saved else "silent"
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
