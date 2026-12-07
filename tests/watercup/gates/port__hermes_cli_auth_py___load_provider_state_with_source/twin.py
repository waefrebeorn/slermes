"""twin for hermes_cli/auth.py:_load_provider_state_with_source."""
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
    PY_FN = "_load_provider_state_with_source"
    C_FN = "_load_provider_state_with_source"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        saved_path = getattr(mod, "_auth_file_path", None)
        try:
            if saved_path is not None:
                mod._auth_file_path = lambda: td / "auth.json"
            store = {"providers": {"nous": {"label": "L1"}}}
            state, src = self._fn(store, fx.get("provider_id") or "nous")
            return "%s|%s" % ((state or {}).get("label"), Path(src).name if src else "None")
        finally:
            if saved_path is not None:
                mod._auth_file_path = saved_path

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
