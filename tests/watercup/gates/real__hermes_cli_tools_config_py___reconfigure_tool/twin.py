"""twin for hermes_cli/tools_config.py:_reconfigure_tool."""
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
    PY_FN = "_reconfigure_tool"
    C_FN = "_reconfigure_tool"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {}
        if hasattr(mod, "_get_effective_configurable_toolsets"):
            saved["_get_effective_configurable_toolsets"] = getattr(mod, "_get_effective_configurable_toolsets")
        if hasattr(mod, "_print_info"):
            saved["_print_info"] = getattr(mod, "_print_info")
        try:
            if "_get_effective_configurable_toolsets" in saved:
                mod._get_effective_configurable_toolsets = lambda: []
            if "_print_info" in saved:
                mod._print_info = lambda *a, **kw: None
            r = self._fn({})
            return "returned" if r is None else "value"
        finally:
            for _n, _v in saved.items():
                setattr(mod, _n, _v)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
