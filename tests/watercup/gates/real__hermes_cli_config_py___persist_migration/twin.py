"""twin for hermes_cli/config.py:_persist_migration."""
import contextlib
import io
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_persist_migration"
    C_FN = "_persist_migration"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_t = getattr(mod, "supports_file_tooling", None)
        saved_b = getattr(mod, "get_config_backend", None)
        try:
            if saved_t is not None:
                mod.supports_file_tooling = lambda: False
            if saved_b is not None:
                mod.get_config_backend = lambda: types.SimpleNamespace(apply_in_memory=lambda *a, **kw: None)
            r = self._fn(fx.get("config") or {})
            return "returned" if r is None else "value"
        finally:
            if saved_t is not None:
                mod.supports_file_tooling = saved_t
            if saved_b is not None:
                mod.get_config_backend = saved_b

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
