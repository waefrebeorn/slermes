"""twin for hermes_cli/auth.py:_write_shared_nous_state."""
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
    PY_FN = "_write_shared_nous_state"
    C_FN = "_write_shared_nous_state"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import hermes_cli.auth_nous as _an
        import contextlib as _cl, tempfile as _tf
        td = Path(_tf.mkdtemp())
        shared = td / "nous_auth.json"
        @_cl.contextmanager
        def _fake_lock(*a, **kw):
            yield
        saved_path = getattr(_an, "_nous_shared_store_path", None)
        saved_lock = getattr(_an, "_nous_shared_store_lock", None)
        try:
            if saved_path is not None:
                _an._nous_shared_store_path = lambda: shared
            if saved_lock is not None:
                _an._nous_shared_store_lock = _fake_lock
            _an._write_shared_nous_state(fx.get("state") or {"access_token": "AT"}, renewal=True)
            return "exists" if shared.exists() else "missing"
        finally:
            if saved_path is not None:
                _an._nous_shared_store_path = saved_path
            if saved_lock is not None:
                _an._nous_shared_store_lock = saved_lock

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
