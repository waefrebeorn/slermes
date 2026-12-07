"""twin for hermes_cli/main.py:_config_default_interface_early."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main.py"
    PY_FN = "_config_default_interface_early"
    C_FN = "_config_default_interface_early"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = types.ModuleType("hermes_cli.config_backend")
        stub.config_exists = lambda p: bool(fx.get("config_exists"))
        stub.read_config_doc = lambda p: fx.get("doc")
        saved_b = sys.modules.get("hermes_cli.config_backend")
        saved_path = getattr(mod, "_early_interface_config_path", None)
        saved_cache = getattr(mod, "_EARLY_INTERFACE_CACHE", None)
        try:
            sys.modules["hermes_cli.config_backend"] = stub
            if saved_path is not None:
                mod._early_interface_config_path = lambda: Path("/x/config.yaml")
            if hasattr(mod, "_EARLY_INTERFACE_CACHE"):
                mod._EARLY_INTERFACE_CACHE = None
            return self._fn()
        finally:
            if saved_b is None:
                sys.modules.pop("hermes_cli.config_backend", None)
            else:
                sys.modules["hermes_cli.config_backend"] = saved_b
            if saved_path is not None:
                mod._early_interface_config_path = saved_path
            if hasattr(mod, "_EARLY_INTERFACE_CACHE"):
                mod._EARLY_INTERFACE_CACHE = saved_cache

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
