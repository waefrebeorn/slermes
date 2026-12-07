"""twin for hermes_cli/main.py:_plugin_cli_discovery_needed."""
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
    PY_FN = "_plugin_cli_discovery_needed"
    C_FN = "_plugin_cli_discovery_needed"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_first = mod._first_positional_argv
        saved_builtin = getattr(mod, "_BUILTIN_SUBCOMMANDS", None)
        try:
            mod._first_positional_argv = lambda: fx.get("first")
            if saved_builtin is not None:
                mod._BUILTIN_SUBCOMMANDS = set(fx.get("builtins") or [])
            return "1" if self._fn() else "0"
        finally:
            mod._first_positional_argv = saved_first
            if saved_builtin is not None:
                mod._BUILTIN_SUBCOMMANDS = saved_builtin

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
