"""twin for hermes_cli/auth.py:_provider_state_transaction."""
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
    PY_FN = "_provider_state_transaction"
    C_FN = "_provider_state_transaction"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import contextlib as _cl
        events = []
        @_cl.contextmanager
        def _fake_auth_lock(*a, **kw):
            events.append("auth")
            yield
        @_cl.contextmanager
        def _fake_shared_lock(*a, **kw):
            events.append("shared")
            yield
        saved_al = getattr(mod, "_auth_store_lock", None)
        saved_nsl = getattr(mod, "_nous_shared_store_lock", None)
        saved_load = getattr(mod, "_load_auth_store", None)
        saved_src = getattr(mod, "_load_provider_state_with_source", None)
        try:
            if saved_al is not None:
                mod._auth_store_lock = _fake_auth_lock
            if saved_nsl is not None:
                mod._nous_shared_store_lock = _fake_shared_lock
            if saved_load is not None:
                mod._load_auth_store = lambda: {"providers": {}}
            if saved_src is not None:
                mod._load_provider_state_with_source = lambda store, pid: ({"label": "L1"}, None)
            with self._fn(fx.get("provider_id") or "nous") as state:
                events.append("inside")
            return "entered" if "inside" in events else "other"
        finally:
            if saved_al is not None:
                mod._auth_store_lock = saved_al
            if saved_nsl is not None:
                mod._nous_shared_store_lock = saved_nsl
            if saved_load is not None:
                mod._load_auth_store = saved_load
            if saved_src is not None:
                mod._load_provider_state_with_source = saved_src

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
