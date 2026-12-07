"""twin for hermes_cli/auth.py:_auth_store_lock."""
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
    PY_FN = "_auth_store_lock"
    C_FN = "_auth_store_lock"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import contextlib as _cl, tempfile as _tf
        td = Path(_tf.mkdtemp())
        target = td / "auth.json"
        events = []
        @_cl.contextmanager
        def _fake_lock(path, holder, timeout, msg):
            events.append("entered")
            yield
            events.append("released")
        saved_fl = getattr(mod, "_file_lock", None)
        saved_holder = getattr(mod, "_auth_lock_holder_for", None)
        try:
            if saved_fl is not None:
                mod._file_lock = _fake_lock
            if saved_holder is not None:
                mod._auth_lock_holder_for = lambda p: "holder"
            with self._fn(target_path=target):
                events.append("inside")
            return "|".join(e for e in events if e != "inside")
        finally:
            if saved_fl is not None:
                mod._file_lock = saved_fl
            if saved_holder is not None:
                mod._auth_lock_holder_for = saved_holder

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
