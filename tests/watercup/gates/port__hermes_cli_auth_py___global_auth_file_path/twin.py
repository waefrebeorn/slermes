"""twin for hermes_cli/auth.py:_global_auth_file_path."""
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
    PY_FN = "_global_auth_file_path"
    C_FN = "_global_auth_file_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        stub = types.ModuleType("hermes_constants")
        stub.get_default_hermes_root = lambda: td
        saved_const = sys.modules.get("hermes_constants")
        saved_home = getattr(mod, "get_hermes_home", None)
        try:
            sys.modules["hermes_constants"] = stub
            if saved_home is not None:
                mod.get_hermes_home = lambda: td
            r = self._fn()
            return "None" if r is None else str(r)
        finally:
            if saved_const is None:
                sys.modules.pop("hermes_constants", None)
            else:
                sys.modules["hermes_constants"] = saved_const
            if saved_home is not None:
                mod.get_hermes_home = saved_home

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
