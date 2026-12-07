"""twin for cli.py:save_config_value."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cli.py"
    PY_FN = "save_config_value"
    C_FN = "save_config_value"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        const_stub = types.ModuleType("hermes_constants")
        const_stub.mkdir_under_hermes_home = lambda p: None
        saved_const = sys.modules.get("hermes_constants")
        had_mkdir = saved_const is not None and hasattr(saved_const, "mkdir_under_hermes_home")
        saved_mkdir = getattr(saved_const, "mkdir_under_hermes_home", None) if had_mkdir else None
        backend_stub = types.ModuleType("hermes_cli.config_backend")
        calls = []
        backend_stub.write_config_key = lambda path, key, value: calls.append((key, value))
        saved_backend = sys.modules.get("hermes_cli.config_backend")
        saved_home = getattr(mod, "get_hermes_home", None)
        try:
            if saved_const is None:
                sys.modules["hermes_constants"] = const_stub
            elif had_mkdir:
                saved_const.mkdir_under_hermes_home = const_stub.mkdir_under_hermes_home
            sys.modules["hermes_cli.config_backend"] = backend_stub
            if saved_home is not None:
                mod.get_hermes_home = lambda: td
            r = self._fn(fx.get("key_path") or "a.b", fx.get("value") or 1)
            return "%s|%s" % (r, calls[0][0] if calls else "none")
        finally:
            if saved_const is None:
                sys.modules.pop("hermes_constants", None)
            elif had_mkdir:
                saved_const.mkdir_under_hermes_home = saved_mkdir
            if saved_backend is None:
                sys.modules.pop("hermes_cli.config_backend", None)
            else:
                sys.modules["hermes_cli.config_backend"] = saved_backend
            if saved_home is not None:
                mod.get_hermes_home = saved_home

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
