"""twin for hermes_cli/plugins.py:_resolve_hook_callback_timeout."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins.py"
    PY_FN = "_resolve_hook_callback_timeout"
    C_FN = "_resolve_hook_callback_timeout"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.config")
        stub.load_config_readonly = lambda: fx.get("config")
        mod = self._mod
        _saved_lcr = getattr(mod, "load_config_readonly", None)
        if _saved_lcr is not None:
            mod.load_config_readonly = lambda: fx.get("config")
        saved_cfg = sys.modules.get("hermes_cli.config")
        try:
            sys.modules["hermes_cli.config"] = stub
            return str(self._fn())
        finally:
            if _saved_lcr is not None:
                mod.load_config_readonly = _saved_lcr
            if saved_cfg is None:
                sys.modules.pop("hermes_cli.config", None)
            else:
                sys.modules["hermes_cli.config"] = saved_cfg

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
