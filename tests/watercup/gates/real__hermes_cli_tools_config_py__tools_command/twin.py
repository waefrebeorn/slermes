"""twin for hermes_cli/tools_config.py:tools_command."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/tools_config.py"
    PY_FN = "tools_command"
    C_FN = "tools_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {}
        for _n in ("_get_enabled_platforms", "_print_tools_summary"):
            if hasattr(mod, _n):
                saved[_n] = getattr(mod, _n)
        args = types.SimpleNamespace(summary=True)
        try:
            if "_get_enabled_platforms" in saved:
                mod._get_enabled_platforms = lambda: []
            if "_print_tools_summary" in saved:
                mod._print_tools_summary = lambda config, platforms: None
            r = self._fn(args, config={})
            return "returned" if r is None else "value"
        finally:
            for _n, _v in saved.items():
                setattr(mod, _n, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
