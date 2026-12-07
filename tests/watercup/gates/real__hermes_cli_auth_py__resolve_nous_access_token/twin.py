"""twin for hermes_cli/auth.py:resolve_nous_access_token."""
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
    PY_FN = "resolve_nous_access_token"
    C_FN = "resolve_nous_access_token"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import contextlib as _cl, tempfile as _tf, time as _time
        td = Path(_tf.mkdtemp())
        @_cl.contextmanager
        def _fake_txn(pid, timeout_seconds=15.0):
            yield ({}, {"access_token": "AT9", "expires_at": "2099-01-01T00:00:00Z"}, td / "auth.json")
        saved_txn = getattr(mod, "_provider_state_transaction", None)
        saved_verify = getattr(mod, "_resolve_verify", None)
        try:
            if saved_txn is not None:
                mod._provider_state_transaction = _fake_txn
            if saved_verify is not None:
                mod._resolve_verify = lambda insecure=None, ca_bundle=None, auth_state=None: True
            return str(self._fn())
        finally:
            if saved_txn is not None:
                mod._provider_state_transaction = saved_txn
            if saved_verify is not None:
                mod._resolve_verify = saved_verify

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
